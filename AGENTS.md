# VibbleOS

VibbleOS is a fork of PebbleOS, the operating system running on Pebble
smartwatches, open to vibecoding: the person asking may not read the code, so
checking it and saying what was checked is your job. Reference watch: Pebble
Time 2 (`obelix`); its emulator is `qemu_pebble/m33`. See
`docs/vibbleos/index.md`.

## VibbleOS rules

These come first where they differ from the PebbleOS rules further down.

- Never write to `coredevices/PebbleOS`: no push, pull request, issue or
  comment. Do not put `#1234`, upstream issue or pull request links, or
  `@name` mentions in commits or pull requests; they notify people there.
  Write "upstream PR 1234".
- `main` is the only branch of `Syax89/VibbleOS`. Work on a local branch, or on a
  branch of your own fork, and never create branches there. Never push to `main`
  or force-push it: changes reach it through the maintainer, after tests and a
  review.
- Pull requests go to `Syax89/VibbleOS`, base `main`. `gh` and GitHub default to
  the upstream repository on a fork, so pass
  `--repo Syax89/VibbleOS --base main`.
- Open a pull request, publish a release or change repository settings or
  GitHub Actions only when the person you work for asks.
- The repository is public: no names, emails, tokens, serial numbers, Bluetooth
  addresses, host paths or logs with personal data in files or commits.
- Never add a `Signed-off-by` line: only the person can.
- Do not report something as working because it compiles. Say which of these
  you did: built, unit tests, emulator, real watch.
- Asked for a new feature, or to change what the wearer sees or does: follow
  `.agents/skills/add-feature/SKILL.md`.
- When a change lands, add it to `docs/vibbleos/features.md`.
- Every new feature gets a UX review before it lands: can the wearer find it
  and use it, and how? Write the steps in `docs/vibbleos/guide.md`, and say what the review was based on (code, emulator or watch).

## Set up, build, run

Checked on Ubuntu 26.04 x86_64 with PebbleOS SDK 0.1.21. System packages are
listed in `docs/getting_started/index.md`; unit tests also need `clang` and
GCC 14 or later.

```shell
# once: the SDK (toolchain and QEMU)
curl -LsSfO https://github.com/coredevices/PebbleOS-SDK/releases/latest/download/pebbleos-sdk-installer.sh
sh pebbleos-sdk-installer.sh --version 0.1.21 --prefix ~/pebbleos-sdk-0.1.21 --defaults
export PEBBLEOS_SDK_ROOT=~/pebbleos-sdk-0.1.21

# once per checkout (about 1 GB of submodules)
git submodule update --init --recursive --depth 1
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt

# Pebble Time 2 firmware
pbl configure --board obelix@pvt -DCONFIG_RELEASE=y pebble/apps/normal
pbl build

# unit tests (slow: budget well over ten minutes)
pbl test -j6

# emulator
pbl -b build-qemu configure --board qemu_pebble/m33 pebble/apps/normal
pbl -b build-qemu build
pbl -b build-qemu run
```

Without a display (servers, agents), keep the standard input of `pbl run` open,
since it is the QEMU monitor, then take screenshots and press buttons from the
same shell:

```shell
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
(sleep 300 | pbl -b build-qemu run > build-qemu/emu.log 2>&1) &
sleep 45   # let it boot
pbl -b build-qemu emulator screenshot --output build-qemu/shot.png
python3 -c 'import socket,time; s=socket.socket(socket.AF_UNIX); s.connect("build-qemu/qemu-mon.sock"); time.sleep(0.5); s.sendall(b"sendkey right\n"); time.sleep(1)'
```

`right` is Select, `left` is Back, `up` and `down` are Up and Down. Open the
PNG and look at it before saying a screen works.

## Before you touch these

A mistake here can leave a watch unable to start, or lose its data, and the
emulator will not catch it. Change them only if the task needs it, explain the
risk to the person first, and mark the change as not tested on hardware unless
it was. Never flash, erase or image a real watch without being asked.

| Area | Paths |
| --- | --- |
| Bootloader images and boot bits (positions never change) | `third_party/bootloaders/`, `pebble/subsys/boot/`, `pebble/include/pebble/boot/bootbit.h` |
| Recovery (PRF) and manufacturing firmware; shared code in `pebble/apps/common` affects them too | `pebble/apps/prf/`, `pebble/apps/mfg/` |
| Pairing store the recovery firmware reads | `subsys/bluetooth/prf_store/` |
| Flash partitions (several copies must stay identical) | `boards/obelix/obelix.dtsi`, `pebble/apps/*/boards/flash-32m.dtsi`, `include/pbl/board/partitions*.h` |
| Flash drivers, file system, erase and reset paths | `drivers/flash/`, `subsys/fs/pfs/`, `subsys/usb/dfu.c`, `subsys/console/imaging.c`, `pebble/apps/common/system/factory_reset.c` |
| Firmware update (`prf_update` rewrites the recovery partition) | `pebble/apps/common/services/{put_bytes,firmware_update,prf_update}/`, `pebble/apps/common/system/firmware_storage.c` |
| OTP, serial number, factory data (locks cannot be undone) | `drivers/flash/otp.c`, `pebble/apps/common/services/mfg_info/` |
| Charger, regulators, battery | `boards/obelix/obelix.dtsi`, `drivers/{power,regulator,mfd}/`, `pebble/apps/common/services/battery/` |
| Binary blobs; the touch controller can be reflashed at boot (`CONFIG_TOUCH_CST816_FW_UPDATE`) | `third_party/nonfree/` |
| Stored data formats (need migration) | `subsys/settings/`, `pebble/apps/normal/shell/normal/prefs.c`, `pebble/apps/common/services/{blob_db,alarms,wakeup,persist}/` |
| App ABI: exported symbol order, app header, GATT service order | `pebble/tools/generate_native_sdk/exported_symbols.json`, `pebble/include/pebble/process_management/pebble_process_info.h`, `include/pbl/bluetooth/gatts.h` |

**Power supplies: check the schematic first.** Before you write a regulator,
load switch or power chip register, or change a rail in the devicetree, find on
the [Time 2 hardware diagram](https://github.com/coredevices/hardware/blob/main/watch/Pebble%20Time%202%20(obelix)/2026-03-29%20Pebble%20Time%202%20(Obelix)%20Block%20Diagram%20and%20Pinout%20v2.pdf)
what that output feeds and whether the change survives a reboot, and say it in
the commit. An output missing from the devicetree is not unused: it may be on by
default. If you cannot check it, do not change it. BUCK2 of the nPM1300 is the
3.3 V of screen, sensors and flash: never switch it off
(`docs/vibbleos/black-screen.md`).

## Preparing a change

1. Read the code around the change and copy its patterns. Keep the diff small.
   For anything on screen, or buttons, touch and motion, follow
   `docs/vibbleos/design/Standard.md`.
2. Build for `obelix@pvt`; build and run `qemu_pebble/m33` for behavior or UI.
   A change to notifications or to a shell also has to build the developer
   shell, which leaves out parts of the normal one:
   `pbl configure --board qemu_pebble/m33 -DCONFIG_PLATFORM_EMERY=y -DCONFIG_SHELL_SDK=y pebble/apps/normal`,
   then `pbl build qemu_image_micro qemu_image_spi`.
3. Run the unit tests that cover it, and add one where feasible.
4. Format with the pinned `clang-format`; new files need the SPDX header
   (`docs/development/conventions.md`).
5. Start a `vibble-<topic>` branch from `main`, locally or on your own fork.
6. Commit as `area: short description` (at most 100 characters) with
   `Assisted-by: LLM`. A commit that lands an upstream proposal is titled
   `vibble: merge upstream PR 1234 (<its title>)` and keeps the original
   authors' commits.
7. Commit sources only: no build outputs, logs or screenshots. Put documents
   specific to VibbleOS in `docs/vibbleos/`, and do not move or reorganize
   files that come from PebbleOS: it makes later imports conflict.
8. Fill in the pull request template: what was built, tested and left untested.
9. When a change lands, add a line to `CHANGELOG.md` too.
10. When a text on screen or a document changes, run
    `python3 tools/check_doc_names.py`: it lists the screen names in the
    VibbleOS documents that the sources no longer have. Fix the document, or add
    a name that is not a watch string to `tools/check_doc_names.txt`.

## Where to change what

Paths starting `C/` are `pebble/apps/common/`, `N/` is `pebble/apps/normal/`;
unit tests are in `pebble/tests/unit/` (`T/`) and `tests/unit/` (`OT/`).

| To change | Code | Tests |
| --- | --- | --- |
| Watchfaces | `N/watch/`, picker `N/system/watchfaces.c` | `T/apps/watch/` |
| Launcher | `N/system/launcher/` | `T/apps/system_apps/launcher/` |
| Settings app and preferences | `N/system/settings/`, `N/shell/normal/prefs.c`, `subsys/settings/` | `T/shell/normal/`, `OT/subsys/settings/` |
| Music, weather, alarms | `N/system/{music.c,weather,alarms}`, `C/services/{music,weather,alarms}` | `T/apps/system_apps/`, `T/services/` |
| Notifications | `C/popups/notifications/`, `N/system/notifications.c`, `C/services/{notifications,timeline}/` | `T/ui/`, `T/services/` |
| Health, activity, sleep | `C/services/activity/`, `N/system/{health,workout}/`, `lib/{kraepelin,vanhees}/` | `T/services/activity/` |
| Bluetooth and phone protocol | `subsys/bluetooth/`, `subsys/pp/`, `C/services/*` endpoints (`docs/subsystems/pp/protocol.md`) | `OT/subsys/`, `T/services/` |
| Backlight, vibration | `C/services/{light,vibes,vibe_pattern}`, `drivers/{backlight,haptics}/`, `subsys/haptics/` | `T/services/`, `OT/drivers/` |
| Buttons, touch | `C/core/input_buttons.c`, `subsys/input/`, `C/services/touch/`, `drivers/input/` | `OT/subsys/input/`, `T/services/` |
| UI widgets and graphics | `pebble/subsys/graphics/`, `C/ui/` | `T/ui/`, `T/graphics/` |
| Fonts and images | `pebble/apps/normal/resources/*/resource_map.json`, `pebble/tools/{resources,font}/` | `T/` |
| Translations | `subsys/i18n/`, `C/services/language_pack/` | `OT/subsys/i18n/` |
| Functions for third-party apps | `C/applib/`, `docs/sdk/exporting.md` | `T/applib/` |
| Emulator-only drivers | `drivers/*/qemu.c`, `drivers/*/sim.c`, `soc/qemu/`, `boards/qemu_pebble/` | `OT/drivers/` |

## Organization

- `docs`: project documentation
- `drivers`: hardware drivers
- `pebble`: the Pebble watch firmware built on PebbleOS
- `pebble/apps`: its applications, `normal` (the firmware), `prf` (recovery)
  and `mfg` (manufacturing), each with its configuration and resources;
  `common` is the code they share
- `pebble/include/pebble`: headers shared across directories, included as `<pebble/...>`
- `pebble/sdk`: application SDK generation files
- `pebble/tools`: tools and generators of the Pebble application: resources,
  app SDK, bundles
- `pebble/tests`: unit and integration tests of the Pebble application
- `samples`: other applications built on PebbleOS, e.g. `hello_world`
- `subsys`: OS subsystems, e.g. logging
- `tests`: OS tests, by kind: `unit`, `integration`, `conformance`, `fuzz`
- `third_party`: third-party code in git submodules, also includes glue code
- `tools`: a variety of tools or scripts used in multiple areas, from build
  system, tests, etc.
- `tools/libs`: Python packages used in multiple areas, e.g. log dehashing,
  console, etc.
- `tools/libs/pbl-cli`: the `pbl` developer CLI
- `tools/cmake`: generators the CMake builds shell out to
- `pebble/sdk/waftools`: waf plugins bundled into the SDK app developers build with

## Documentation

Contributor documentation lives in `docs/` (published at
https://pebbleos.readthedocs.io). Prefer pointing to or extending those
pages over duplicating knowledge here: `docs/community/contributing.md`
(DCO, commit and AI-usage rules), `docs/pbl/` (the `pbl`
CLI, one page per command, and `extending.md` for how to extend it),
`docs/sdk/exporting.md` (SDK export machinery),
`docs/development/emulation/emulator.md` (emulator workflow),
`docs/development/tests/integration.md` (pytest suite on QEMU and devices).

## Code style

- clang-format for C code, the version pinned in `requirements.txt`; other
  versions format some lines differently and fail CI
- ruff for Python code
- Keep code comments short and concise. Extended descriptions can be kept in
  the Git commit message.
- Do not put references to issues in the code, only add those to the Git commit message.

## Logging

- `PBL_LOG_WRN` / `PBL_LOG_ERR` are for warnings and errors — use them as
  the names suggest.
- Default to `PBL_LOG_DBG` for routine lifecycle / state-transition logs.
  Reserve `PBL_LOG_INFO` for events that genuinely warrant attention in a
  default-level log capture; if a code path can fire repeatedly under
  normal use (e.g. play/pause spam, frequent state changes), it must not
  log at INFO.

## Firmware development

- Configure: `pbl configure --board BOARD_NAME APP`

  - Board names can be obtained from `pbl configure --help`
  - `APP` is the application directory: `pebble/apps/normal` (firmware),
    `pebble/apps/prf` (recovery), `pebble/apps/mfg` (manufacturing) or a
    sample
  - `-DCONFIG_RELEASE=y` enables release mode

- Build firmware: `pbl build`
- Run tests: `pbl test`

## Hardware on this host

- `pbl lab --json` lists the watches, power supplies and dongles wired to
  this host (from its lab file), whether their ports are there, which one
  runs the build, and which session holds each port. Check it instead of
  guessing serial ports; device commands take their ports from it.
- `pbl power on` powers the build's watch from its lab supply and keeps it
  powered in the background until `pbl power off`; meanwhile
  `pbl power measure --json`, or `start`/`stop` around other work, measure
  its current. Power it off when done: it blocks itest on that watch. See
  `docs/pbl/power.md`.
- A port held by another session is in use: wait, with `--wait [SECONDS]` on
  the command, or ask, never kill the holder. See `docs/pbl/lab.md`.

## Submodules in agent workspaces

The submodules are large. In disposable or isolated agent workspaces, do not
initialize every submodule recursively. Initialize only the submodule needed
for the current build or task, using a shallow clone:

```
git submodule update --init --depth 1 -- path/to/submodule
```

Add `--recursive` only when that specific submodule requires its own nested
submodules. If a task needs submodule history, deepen only that submodule.
Workspace providers should reuse local Git object stores and copy-on-write
checkouts when available; agents must not symlink a writable submodule checkout
from another workspace because that breaks workspace isolation.

## Adding a new SDK function

Exposing a function to third-party apps requires three coordinated changes
(applib wrapper + syscall, `exported_symbols.json` registration, SDK
revision bump) — the firmware build alone won't surface it to apps. Follow
`docs/sdk/exporting.md` whenever an `applib/` function should
become callable from user apps.

## Git rules

In VibbleOS, two of these differ: agents never use `-s` or add `Signed-off-by`
(only the person does), and a PebbleOS issue is written "upstream issue 1234",
never `Fixes #1234`. A co-author line added by the person's tool is allowed.

Main rules:

- Commit using `-s` git option, so commits have `Signed-Off-By`
- Always add an `Assisted-by: LLM` trailer; never name the model, tool or vendor
  (no `Co-Authored-By` lines)
- Commit in small chunks, trying to preserve bisectability
- Commit format is `area: short description`, with longer description in the
  body if necessary
- Run `gitlint` on every commit to verify rules are followed
- Follow the pull request and AI rules in `docs/community/contributing.md`
- End the body with one line for the release notes, written for watch owners:
  `Explainer: <what changes for the person wearing the watch>`, or
  `User-facing: no` for builds, tests, refactors, tooling and internal fixes.
  Example: `Explainer: Notification banners show the group chat and sender`

Others:

- If fixing Linear or GitHub issues, include in the commit body a line with
  `Fixes XXX`, where XXX is the issue number.
