---
name: add-feature
description: Use when someone asks for a new feature in VibbleOS, or to change what the wearer sees or does.
---

# Adding a feature

The person asking may not read code. Do every step below, and tell them which
ones you could not do. `AGENTS.md` has the commands and the risky areas.

## 1. Before writing code

- Say in two lines what the wearer will get, and where they will find it.
- Check "Before you touch these" in `AGENTS.md`. If the feature needs one of
  those areas, explain the risk and wait for a yes.
- Look for the same thing in `docs/vibbleos/features.md` and in upstream
  PebbleOS (read only).

## 2. Off by default

- Ship it off: the wearer turns it on. Turn it on by default only if the person
  asks for that.
- A boolean setting needs a key, a default and a setter in
  `pebble/apps/normal/shell/normal/prefs.c`, an entry in `prefs_values.h.inc`
  next to it, and a declaration in `pebble/include/pebble/shell/prefs.h`. Copy
  an existing one, such as `buttonLockPrivacy`.
- If it cannot be trusted without a try on a watch and could cost data or
  battery, keep it out of standard builds behind `CONFIG_EXPERIMENTAL_FEATURES`.
- With the option off, the watch behaves as before. Test that too.

## 3. Power

Answer these, also when the answer is "nothing":

- Does it add a timer or a periodic wake? Turn on a sensor, the screen, the
  motor or the radio? How often, and for how long?
- Does it stop when it should: after use, while charging
  (`battery_is_usb_connected()`), in low power mode (`low_power_is_active()`),
  and when the watch lies still (Stand-By Mode)?

Never write a cost or a saving you did not measure. Without a measurement, write
"not measured" (`docs/pbl/power.md` explains how to measure).

## 4. Tests

- Add a unit test in `pebble/tests/unit/` or `tests/unit/`, then run it with
  `pbl test -R <name>`. Run all of `pbl test` once before the change is merged.
- Build for `obelix@pvt`. Guard calls to hardware that other boards lack, for
  example with `CONFIG_SERVICE_HRM`: GitHub also builds other boards and the
  samples.
- For anything on screen, look at it in the emulator
  (`.agents/skills/working-with-qemu/SKILL.md`).

## 5. Texts and Italian

- Screen texts are in English, wrapped like the ones around them
  (`pbl_i18n_noop`, `pbl_i18n_get`).
- Add each new or changed text to `pebble/lang/it_IT/it_IT.po`. The Time 2
  firmware build includes it; build the pack only for other boards
  (`pebble/lang/it_IT/README.md`).
- Check English and Italian with *Settings > Display > Text Size > Larger*:
  nothing cut off, and a message stays long enough to be read.

## 6. Usability check

Follow `docs/vibbleos/design/Standard.md`, then answer:

- Can the wearer find it, and tell whether it is on?
- Can they use it with buttons, and with touch turned off?
- What do they see when it works, when it cannot work, and how do they turn it
  off?

If you can, have someone who did not write it (a person or a second agent) check
this. Say what the check was based on: code, emulator or watch.

## 7. Documents

In the same change:

- `docs/vibbleos/guide.md`: where it is, the steps, what the wearer sees, open
  points.
- `docs/vibbleos/features.md`: one row with where, default, how far it was tried
  and known limits.
- `CHANGELOG.md`: one line under the version that is not released yet.

## 8. Report

In plain words: what it does, where it is, whether it is on, and which of these
you did: built, unit tests, emulator, real watch. List what is left to try on a
wrist.
