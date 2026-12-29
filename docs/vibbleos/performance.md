# Firmware timing

How long the Time 2 firmware takes to start and to answer, and where the time
goes. Written on 26 December 2026 from one analysis round; it is a reading of
the current state, not a target.

Every number here has one of these labels. Do not mix them.

| Label | Meaning |
| --- | --- |
| **Watch** | Read from the log of one real Time 2, in whole seconds |
| **Emulator** | Measured in `qemu_pebble/m33` on a computer. The processor is the computer's, flash has no waits and sensors are simulated: **these are not times of the watch** |
| **Calculated** | From constants in the code or the device tree |
| **Not measured** | No number exists yet |

## In short

- In the two starts seen on a real watch, Bluetooth was up within 1 second and
  the phone channel was open 4 to 5 seconds after the restart (**watch**).
- In the emulator a clean start reaches the app menu in about 1.3 seconds, and
  opening the menu from the watchface is the slowest step, 479 ms (**emulator**).
- How long the watch takes before its first log line, and how long a screen
  update really takes, are **not measured**.

## Start

### On a real watch

One restart per build, from the watch log. The log has whole seconds, and the
time before its first line cannot be seen.

| Milestone after the restart | Build `0fb3ff23d` | Build `b0df50ae4` |
| --- | --- | --- |
| Launcher started | same second | same second |
| Bluetooth connected | +1 s | +1 s |
| Activity tracking started | +2 s | +1 s |
| Channel with the phone app open | +4 s | +5 s |

Opening that channel took 1.1 s and 2.1 s. It also depends on the phone, so the
two columns are not a comparison between builds.

### In the emulator

Measured on build `7457fb036`, three starts with empty flash.

| Step | Time |
| --- | --- |
| Clean start to the prompt | 1.3 to 1.4 s (median 1.3 s) |
| From the first log line to the app menu | 60 to 80 ms |

The first app after a start is the app menu, not the watchface. The watchface
shows on Back, or by itself after 30 s without input (from the code).

### Fixed waits during a start

**Calculated** from the code, not timed. They overlap and several apply only in
some cases, so do not add them up.

| Step | Wait |
| --- | --- |
| Screen power-up | 33 ms; up to 500 ms more if it was just switched off |
| Touch controller reset | 120 ms |
| Light sensor | 40 ms |
| Heart sensor | 31 ms |
| Compass | 22 ms |
| Vibration motor | 10 ms |
| Reading the clock chip | up to 1 s if it is not ready |
| File system: free space prepared at every start | 844 KiB, capped at 15 s |
| Restoring data logging sessions | a code comment says 2 to 4 s with many sessions |
| System resources | checked twice, up to 2 MiB each time |

The bootloader is a binary with no source in the repository: its time is **not
measured**.

## Buttons, menus and animations

**Emulator**, build `7457fb036`, from a button press of 40 ms.

| Action | First change on screen | End of the transition |
| --- | ---: | ---: |
| Open the app menu from the watchface | 271 ms | 479 ms |
| Open the Music app | 84 ms | 447 ms |
| Back from Music to the menu | 60 ms | 421 ms |
| Scroll down in the menu | 27 to 33 ms | 389 ms |
| Back from the menu to the watchface | 53 to 63 ms | 227 to 234 ms |

```text
First change (emulator, ms)
Open menu from watchface  ###########################  271
Open Music                ########                      84
Back from Music           ######                        60
Back to watchface         #####                         53
Scroll the menu           ###                           33
```

- Animations run at about 30 frames per second.
- The watchface minute change is one frame, with no animation.
- Light and notification timings were also taken, but their raw records were not
  kept, so they could not be checked again and are left out.

**Why the menu is slow to open** (from the code): the app menu is a separate
app that starts again each time, with its memory cleared and its icons and
previews rebuilt.

**The screen itself** (**calculated** from the device tree): a full update takes
about 65 ms, while full screen animations ask for a new frame every 33 ms. If so,
the watch shows fewer frames than the emulator. **Not measured** on a watch.

## Work that repeats

From the code, not timed.

- Once a minute: activity, clock change and battery checks, on separate timers.
- Every 10 minutes by default: a heart rate window of at most 60 s. With
  *Oxygen* on (off by default), also a blood oxygen window of up to 120 s.
- Every 15 minutes: the sleep file is written through a handle kept open, and
  the activity file is opened only if something changed. Before, both were
  opened and read again each time.
- Seconds are ticked only when an app asks for them.

## Strong and weak points

Strong:

1. The firmware works on events. At rest the watchface draws once a minute.
2. Menus and apps animate at a steady rate, and ordinary screens send only the
   lines that changed.
3. Some waste is already cut: no rewriting the same values to flash, no month
   of history read at each step, no file opened on a still quarter hour, fewer
   redraws in Health.

The heart animation, **calculated** from the code: a hidden card saves about
828 timer wake-ups in the first 29 s of Health; a visible one draws about 14
frames a second instead of 29.

Weak:

1. Opening the menu from the watchface is the slowest thing you do often.
2. Some periodic work can still be avoided: information messages written to
   flash and separate minute timers.
3. Start and screen times on the real watch are unknown.

## Proposed changes

Item 2 exists as an [experimental option](battery.md#shared-minute-wake-up),
off by default and not measured; the others are not done. In order of expected
gain:

1. Keep the app menu ready, or prepare its first screen, so that it opens without
   starting again. Up to about 270 ms per opening in the emulator.
2. One wake-up per minute instead of several.
3. Before changing the animations, measure the screen on a watch.

## How to measure on a watch

- A diagnostic build that keeps cycle counter readings in memory at each start
  step and screen update, read over the debug connector.
- A logic analyser on a spare pin and on the screen lines, and an external power
  meter.
- A high speed video (240 frames per second or more) of button press to first
  change, ten times per action.
