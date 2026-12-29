# Battery and power saving on Pebble Time 2

Everything here comes from reading the code at `035f5c192`, and at `7c5991219`
for the charge limit and the percentage timing; menu names are those of `main`
at `00d27e6bd`, the coming 1.0.1 ([what moved](guide.md#menus-in-101)). **Battery drain and
battery life have not been measured on a real watch yet**, so every saving
mentioned below is an estimate.

The battery percentage is shown in the app list, on the *Settings* row. It may
read slightly differently from earlier versions, because its timing now keeps
fractions of a second.

## Small savings built in

Nothing to set. Read in the code at `53195dd10`, not measured: the fast Bluetooth
mode after connecting and reconnecting lasts 10 seconds instead of 30, the
activity service and the heart rate sensor skip writes that change nothing, and
the light sensor is left off when the backlight cannot use it.

## Backlight

The backlight is the main thing you can control: *Settings > Display >
Light preset*.

| Preset | Brightness | Turns off after | Adapts to room light |
| --- | --- | --- | --- |
| *Standard* (default) | Medium (50%) | 3 s | Yes |
| *Battery Saver* | Half of Standard (25%) | 3 s | Yes, dimmer |
| *Max Brightness* | Full (100%) | 5 s | Yes, brightest |
| *Advanced* | As you set it | As you set it | As you set it |

The percentages are relative to the brightest level VibbleOS uses on this watch.
*Battery Saver* only changes the backlight: it is not a power saving mode for
the whole watch. Brightness follows the room each time the screen lights; it
does not change while the screen stays on, because the light sensor sits under
the display.

*Wake on motion* is its own row in *Display*, visible with every preset and
**on by default** in them all. Turning it off does not change the light preset,
and choosing a preset does not turn it back on. Its submenu has:

- *Wake on motion*: a wrist movement lights the screen. Off means fewer
  unwanted light-ups. With *Backlight* off the row still shows the choice and
  adds the reason: *On · light off* (*Sì · luce spenta*) while on, *Off* (*No*)
  while off; tapping it changes the choice as usual.
- *Night off* (*Non di notte*): on by default, keeps motion from lighting the
  screen between 22:00 and 07:00, local time. Turn it off to allow motion all
  night. The Display row then reads *On · no 22-07* (*Sì · no 22-07*); with
  minutes it reads, for example, *On · no 22:30-07:00*.
- *Night hours* (*Orari di notte*): changes those two hours in a screen titled
  *Night off*, with *From* (*Da*) and *To* (*A*). Changing them does not leave
  the current light preset.

Motion never lights the screen while the activity service reports sleep. Buttons
and touch still use the light then. Motion is also blocked in Quiet Time unless
*Light While Silent* allows it, and of course when *Backlight* is off. While
any of these blocks applies, the watch stops asking the motion sensor for
events, so the wrist does not wake it for nothing; it checks again when a
setting changes and every minute for the night hours and sleep state. Shake
gestures and step counting are unchanged.

The *Wake on motion* Quick Action has the same name, asks before switching it
on or off, and says in the result when the light is blocked (*light off*,
*night off*, *asleep* or *Quiet Time*).

With *Advanced*, a *Light settings* entry appears in *Display*. It has:

- *Backlight*: on or off altogether.
- *Light on touch*: *Double Tap* (default), *Tap* or *Off*.
- *Light sensor*: use the light sensor.
- *Auto brightness*: how much the brightness follows the room.
- *Intensity* (or *Max Intensity*) and *Light duration* (3, 5 or 8 seconds).

## Health measurements

*Settings > Health* sets how often the watch measures: *Heart rate checks* for
heart rate and *Oxygen checks* for blood oxygen. A longer interval or *Never*
means fewer measurements, but also less health data.

*Settings > Battery > Still mode*, on by default, saves power when the watch
is still. After about 30 minutes without movement it also stops the automatic
heart rate and blood oxygen readings, until you move the watch. One exception:
while sleep is in doubt, a
[short heart rate check](guide.md#sleep-and-heart-rate) can still run. The row
says what stops; see [Still mode](guide.md#still-mode).

On `main` the Health app no longer keeps the heart sensor on while it is open.
[Measure heart rate now](guide.md#measure-heart-rate-now) runs it for at most 45
seconds.

## Low battery and charging

- At 4% or less, and not charging, the watch enters its low power mode and stops
  background activity. Charge it to leave that mode.
- The watch charges at up to 190 mA, to 4.35 V.
- You can limit the charge to 80% or 90% in *Settings > Battery > Charge limit*.
  It is off by default and has never been tried on a real charger. Read
  [Charge limit](guide.md#charge-limit) before turning it on.

## Experimental power options

For developers, not in any release or normal package (the trial packages from
`prova27` on have it on). `CONFIG_VIBBLE_POWER_EXPERIMENTS`
(**off by default**, needs `CONFIG_EXPERIMENTAL_FEATURES`) changes these things
on Time 2. With the option off the watch behaves as before.

| Change | What could go wrong |
| --- | --- |
| Battery and stillness checks every 5 minutes instead of 1 (still 1 while charging or at 20% or less) | The percentage updates later; *Still mode* starts after 30 to 35 minutes |
| Motion sensor read in 10 second batches instead of 5 | Steps and sleep update later; more memory used |
| Internal clock calibrated every 5 minutes instead of 1 | It follows temperature changes more slowly |
| Anti-freeze check every 14 seconds instead of 10 | A freeze is caught a little later |
| Stuck motion interrupt recovered every 15 seconds instead of 5, when only shakes are watched | Slower recovery |
| *Wake on motion* uses a wrist tilt detector inside the sensor, at 26 Hz: turning the wrist lights the screen, shaking does not | The light may come on at the wrong time or not at all, and **power use may go up** |
| The audio chip's clock and its feed from the main crystal are switched off while nothing plays or records | Sounds or **dictation may stop working**: try both. The chip maker's software never switches them off |

**Removed: switching off the second power output (BUCK2).** On a Time 2 that
output is the 3.3 V supply of the screen, the memory and the sensors, so the
first build with these options left a watch with a black screen. If you have
such a build, do not use it, and see
[If the screen stays black](black-screen.md). The watch was recovered.

Automated tests and a build with the option on passed. One trial package with
the options on was installed on one watch and left it black, because of the
change removed above. **The changes in the table have not been judged on a watch
and no power was measured.** The ST wrist tilt program stores its thresholds in
g (about 0.174 g, or 10 degrees) and the sensor converts the accelerometer data
to its range automatically, so the ±4 g range is not a problem. What remains
unverified is whether the gesture, the orientation on this watch and the
interrupt clearing work, and whether power use goes up.

The wrist tilt program comes from an STMicroelectronics example, copyright 2025
STMicroelectronics, under the BSD-3-Clause license: see
[`lsm6dso_wrist_tilt.LICENSE`](../../drivers/sensor/imu/lsm6dso_wrist_tilt.LICENSE).

## Shared minute wake-up

For developers, not in any release or normal package (the trial packages from
`prova27` on have it on). `CONFIG_VIBBLE_MINUTE_WAKEUPS`
(**off by default**, needs `CONFIG_EXPERIMENTAL_FEATURES`) uses one wall-clock
timer at each minute boundary instead of separate timers for the clock's DST and
hourly chime check, activity minute work, battery sampling, the scheduled dark
mode, minute ticks for a watchface and the motion light's night and sleep
check. With the option off every service keeps its own timer and behavior is
unchanged.

When it is on, all the minute work runs from the one timer in the high-priority
work queue. The battery keeps its one-minute period, or its five-minute period
if `CONFIG_VIBBLE_POWER_EXPERIMENTS` is also on, including the one-minute fast
period while charging or at low battery. Seconds ticks for watchfaces and forced
battery updates on charger events keep their own timers.

Unit tests cover the shared timer and both option states; the code has not been
tried on a watch and no power was measured. Expected saving: the other
wall-clock items at the minute boundary already expire together in one wake-up,
so the shared timer removes only the separate activity check 10 ms later while
Health Tracking is on (up to 1,440 fewer wake-ups a day, about 0.02 µA
estimated), plus the duplicate timer and work items of the other services. The
risk is a missed or late minute update for one of the six users, for example an
hourly chime, a dark mode change or a battery sample.

## To make the battery last longer

1. Choose *Light preset > Battery Saver*.
2. For finer control, choose *Advanced*, keep *Light duration* at 3 seconds
   and turn *Wake on motion* off.
3. Keep *Max Brightness* for when you need it.
4. If the battery suddenly drains faster, note when it happens and what you were
   using: that is what helps to find the cause.

## What has been checked

| | |
| --- | --- |
| Read in the code | Menus, presets, timeouts, low power threshold, charging limits |
| Tried on a computer | Charge limit: automated tests, menu seen in the emulator |
| Estimated | Every saving |
| Measured on a watch | Nothing yet |
