# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

# Windows that guard an action against stray touches, each driven through the real recognizers and
# touch-nav bridge. Every test includes the whole source of its window, so the linker is left to
# drop the parts it does not reach and what they would pull in.
if(APPLE)
  set(touch_guard_gc -Wl,-dead_strip)
else()
  set(touch_guard_gc -Wl,--gc-sections -Wl,-z,start-stop-gc)
endif()
# Without this, AddressSanitizer's registration of globals keeps every table, and all it points to
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
  set(touch_guard_options -fsanitize-address-globals-dead-stripping)
else()
  set(touch_guard_options --param=asan-globals=0)
endif()

set(touch_guard_sources
  pebble/subsys/graphics/draw/gtypes.c
  pebble/subsys/graphics/ui/layer.c
  pebble/subsys/graphics/ui/recognizer/recognizer.c
  pebble/subsys/graphics/ui/recognizer/manager.c
  pebble/subsys/graphics/ui/recognizer/pan.c
  pebble/subsys/graphics/ui/recognizer/swipe.c
  pebble/subsys/graphics/ui/recognizer/velocity.c
  pebble/subsys/graphics/ui/recognizer/tap.c
  pebble/subsys/graphics/ui/recognizer/touch_nav.c
  tests/unit/support/fakes/fake_rtc.c
  pebble/tests/unit/support/fakes/fake_tz_storage.c
)

foreach(name clear_history app_fetch)
  pebble_unit_test(test_touch_guard_${name}
    SOURCES ${touch_guard_sources}
    DEFINES CONFIG_TOUCH
    LIBS ${touch_guard_gc}
    COMPILE_OPTIONS ${touch_guard_options}
  )
endforeach()

# The shutdown question depends on the display size
pebble_unit_test(test_touch_guard_shutdown
  SOURCES ${touch_guard_sources}
  DEFINES CONFIG_TOUCH
  LIBS ${touch_guard_gc}
  COMPILE_OPTIONS ${touch_guard_options}
  PLATFORMS emery flint
)

pebble_unit_test(test_touch_guard_phone_ui
  SOURCES
    ${touch_guard_sources}
    pebble/apps/common/popups/phone_formatting.c
    pebble/tests/unit/support/stubs/stubs_animation.c
  DEFINES CONFIG_TOUCH
  LIBS ${touch_guard_gc}
  COMPILE_OPTIONS ${touch_guard_options}
)
