# Battery and power saving on Pebble Time 2

Everything here comes from reading the code at `035f5c192`. **Battery drain and
battery life have not been measured on a real watch yet**, so every saving
mentioned below is an estimate.

The battery percentage is shown in the app list, on the *Settings* row.

## Backlight

The backlight is the main thing you can control: *Settings > Display >
Backlight*.

| Preset | Brightness | Turns off after | Adapts to room light |
| --- | --- | --- | --- |
| *Standard* (default) | Medium (50%) | 3 s | Yes |
| *Battery Saver* | Half of Standard (25%) | 3 s | Yes, dimmer |
| *Max Brightness* | Full (100%) | 5 s | No |
| *Advanced* | As you set it | As you set it | As you set it |

The percentages are relative to the brightest level VibbleOS uses on this watch.
*Battery Saver* only changes the backlight: it is not a power saving mode for
the whole watch.

With *Advanced*, a *Backlight Settings* entry appears in *Display*. It has:

- *Backlight*: on or off altogether.
- *Wake on motion*: a wrist movement lights the screen. Off means fewer
  unwanted light-ups.
- *Wake on touch*: *Double Tap* (default), *Tap* or *Off*.
- *Ambient Sensor*: use the light sensor.
- *Dynamic Backlight*: how much the brightness follows the room.
- *Intensity* (or *Max Intensity*) and *Timeout* (3, 5 or 8 seconds).

During Quiet Time, *Settings > Quiet Time > Backlight* chooses whether motion,
touch and notifications light the screen.

## Health measurements

*Settings > Health* sets how often the watch measures: *HR Monitoring* for heart
rate and *SpO2 Monitoring* for blood oxygen. A longer interval or *Disabled*
means fewer measurements, but also less health data.

## Low battery and charging

- At 4% or less, and not charging, the watch enters its low power mode and stops
  background activity. Charge it to leave that mode.
- You cannot set a charge limit. The watch charges at up to 190 mA, to 4.35 V.

## To make the battery last longer

1. Choose *Backlight > Battery Saver*.
2. For finer control, choose *Advanced*, keep *Timeout* at 3 seconds and turn
   *Wake on motion* off.
3. Keep *Max Brightness* for when you need it.
4. If the battery suddenly drains faster, note when it happens and what you were
   using: that is what helps to find the cause.

## What has been checked

| | |
| --- | --- |
| Read in the code | Menus, presets, timeouts, low power threshold, charging limits |
| Estimated | Every saving |
| Measured on a watch | Nothing yet |
