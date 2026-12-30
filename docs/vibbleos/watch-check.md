# Watch check

For a first try of a `main` build on a Pebble Time 2, written for test package
`prova29` (later trial packages can use it too), built with the experimental
options on: the [power options](battery.md#experimental-power-options), the
[shared minute wake-up](battery.md#shared-minute-wake-up), [short
naps](sleep.md#short-naps-with-heart-rate) and hands-free calls with the *Call*
app. Install it as in [Install on a Pebble Time 2](install.md), keeping the
official firmware file at hand. Answer each line **yes** or **no**; for a no,
add what you saw. Skip a line if your build does not have that screen or
setting. If the watch freezes or restarts by itself, note what you were doing
and stop.

*Firmware* and *Package* lines in *Settings > System > Information*: ______________________

## Three checks for this package

**First, if you slept with the trial package you have now:** open *Last night*
on the sleep card and send the report ([The diary](#the-diary)) before you
update.

Short of time after installing? Do only these. With the experimental options,
shaking the watch does **not** light the screen: turn the wrist. *Settings >
Display > Wake on motion* has the switch, *Night off* and *Night hours*. *Night
off* is on by default, so from 22:00 to 07:00 the wrist does not light the
screen: try P1 before 22:00, or turn *Night off* off first.

| # | Try | Yes / No |
| --- | --- | --- |
| P1 | In dim light, turn the wrist and hold it for half a second: the screen lights. After 22:00 it does not, a button still does, and after 07:00 the next morning the wrist lights it again. | |
| P2 | *Settings > Display > Wake on motion*: turn it off and on again. The light preset does not change, and the row reads *On · no 22-07*. | |
| P3 | Walk for a minute: today's steps go up. With *Shake to Close* on, two shakes still close a notification. *Package* in *Settings > System > Information* shows the package you installed. | |

## Fixes after `prova28`

Only for a build newer than `prova28`.

| # | Try | Yes / No |
| --- | --- | --- |
| F1 | Put *Wake on motion* in [Quick Actions](guide.md#menus-in-101) and run it: it asks first. With *Backlight* off and the motion light on, the result and the *Display* row say *light off*. Turning it off does not change the light preset. | |
| F2 | After a day with a nap: the sleep total in *Health* does not include it. | |
| F3 | *Settings > System > Information* has an *Experimental* row. Turning *Oxygen* on shows a notice that can be read in full. | |

## Fixes after `prova29`

Only for a build newer than `prova29`. Short of time? Try G1, G2 and G3.

| # | Try | Yes / No |
| --- | --- | --- |
| G1 | On a watchface left alone for a few minutes, light off, hold a finger still for a second: no ring, nothing opens. Press a button and hold again: the menu opens. | |
| G2 | Open the sleep, heart rate and blood oxygen details: dragging scrolls them, and a tap outside the button starts nothing. | |
| G3 | Pause a workout, then rest a finger on the stop icon at the side for two seconds: it stays paused. | |
| G4 | On a day with an afternoon nap, open *Last night* in the evening: *Start* and *End* still show the night's battery levels. | |
| G5 | *Measure oxygen* twice in a row, both with a result: the detail counts two readings more. | |
| G6 | With *Oxygen* off, the oxygen detail shows a dash instead of the last reading. | |
| G7 | With a Quiet Time schedule that covers this moment, *Settings > Quiet Time > Silence now* reads *On*; select it and a new notification vibrates again. | |
| G8 | *Settings > Bluetooth*: the *Airplane mode* row shows only *On* or *Off*. *Settings > System > Information > Legal* shows `repebble.com/terms`. | |
| G9 | Finish a *Cycling* workout with heart rate on: the average heart rate appears once. | |

## Experimental options

Only in trial packages. None of them has been confirmed on a watch. If something
goes wrong, install the previous package again.

| # | Try | Yes / No |
| --- | --- | --- |
| E1 | With *Settings > Display > Wake on motion* on, outside *Night hours*: turning the wrist lights the screen (shaking does not), and over a day it does not light by itself. | |
| E2 | After a day of use, the battery lasted as long as before or longer. | |
| E3 | *Health tracking* on and *Heart rate checks* not *Never*, watch on the wrist: nap for about half an hour between 12:00 and 21:00. *Health* shows it. It counts only if the heart rate drops at least 5 beats below your resting value (70 unless changed), so for a no, note your heart rate and the check interval. | |
| E4 | With *Hands-free Calls* on (*Settings > System > Developer > Calls*): a call can be answered and heard on the watch. | |

## Start here

| # | Try | Yes / No |
| --- | --- | --- |
| A1 | Time, buttons, touch and notifications work as before. | |
| A2 | With the screen lit, hold a finger on the watchface: a ring fills and the app menu opens; lift early and nothing opens. It never opened by accident. | |
| A3 | *Settings* puts everyday entries first, with *Quick Actions* on the first page, and you find what you look for ([what moved](guide.md#menus-in-101)). | |
| A4 | With *Shake to Close* on: lighting the screen with the wrist leaves the notification there, and two shakes close it. | |
| A5 | In Italian (*Settings > Display > Language > Italiano*, built in): walk through *Settings* and *Quick Actions*; no name is cut off or unclear. | |
| A6 | With an iPhone, open a notification and choose *Dismiss on phone* (*Togli dal telefono*): it leaves the phone too. | |
| A7 | In a long menu, a quick flick moves a few rows and stops. | |
| A8 | Note today's steps, then *Settings > System > Shut Down* and turn on again: steps, distance and last night's sleep are still there. | |

## Notification strip

*Settings > Notifications > Watchface Strip* on. It is off by default and has
not been seen on a screen: note anything cut off or covered.

| # | Try | Yes / No |
| --- | --- | --- |
| S1 | On the watchface, a message shows icon, sender and first line at the bottom, and the time can still be read. | |
| S2 | Up, Down, Select or a tap on the strip opens the whole message, without a second vibration. | |
| S3 | Back, or a right swipe on the strip, hides it; the message is still in *Notifications*. | |
| S4 | Left alone, it goes away after *Notification duration*; with *Until closed* it stays. | |
| S5 | Inside an app, a message still opens full screen. | |

## Dictation

For example, a voice reply to a message.

| # | Try | Yes / No |
| --- | --- | --- |
| D1 | Speak, then stop: it ends by itself after about two and a half seconds, and the text is complete. | |
| D2 | While it says *Listening* (*In ascolto*), press Up: a short buzz, and a padlock appears in the text. | |
| D3 | Locked, stay silent for five seconds, speak again, then press Center: both parts are in the text. | |
| D4 | Lock again and press Back: nothing is sent. | |
| D5 | Lock again and wait: it stops by itself after at most 15 seconds. The next dictation starts unlocked. | |
| D6 | Tap the padlock instead of pressing Up: it locks too. A tap elsewhere does nothing. | |

## Screen and light

| # | Try | Yes / No |
| --- | --- | --- |
| L1 | *Settings > Display > Backlight Color*: another colour changes the light. | |
| L2 | With dark mode on, dismiss a notification: the screens and the transition are black, not gray. | |
| L3 | *Notification Light* off and *Call Backlight* on: a call lights the screen, a message does not. | |
| L4 | Change the time zone on the phone, then change it back: the watchface follows at once. | |

## Health

*Health tracking* and *Oxygen* on.

| # | Try | Yes / No |
| --- | --- | --- |
| H1 | Keeping still, a blood oxygen reading appears on its card, and a tap opens its detail. | |
| H2 | Heart rate card, Select, *Measure HR*, charger unplugged: a number in BPM comes out within 45 seconds. | |
| H3 | Start it again and press Back: it stops and says *Measurement cancelled*. | |
| H4 | Blood oxygen detail, *Measure oxygen*, charger unplugged, arm still: a percentage comes out within two minutes. Write down the seconds and how many tries it took. | |
| H5 | While measuring and at the result, icon and text are centred and nothing touches an edge. | |
| H6 | *Battery > Still mode*, off and on again: the notice stays until you close it. | |
| H7 | With *Active heart rate* off: *Workout* says once that heart rate is hidden. | |
| H8 | If a measurement ends with *Lettura incerta* (*Uncertain reading*): it has a value and a warning, and stays until you close it. | |
| H9 | With *Heart rate checks* on, after an hour with the wrist flat on a desk: the card has a reading from that hour. | |
| H10 | With *Oxygen* off, the oxygen card is still listed; open it and choose *Turn on oxygen*: the measure button appears. | |

## Charging and large text

| # | Try | Yes / No |
| --- | --- | --- |
| C1 | Optional, *Charge limit* at 80% on the charger: *Charging paused* shows with 80%, and charging stops there. | |
| C2 | With *Text Size > Larger*: the screens above can be read in full. | |

## One night

*Health tracking* and *Heart rate checks* on, watch on the wrist.

| # | Try | Yes / No |
| --- | --- | --- |
| N1 | In the morning, sleep card then Select: *Last night* shows the night. | |
| N2 | Its start and end are within about half an hour of the real ones. | |
| N3 | *Start* and *End* under *Battery* both show a number. | |
| N4 | The green light on the back did not bother you. | |

Went to sleep: ______ Woke up: ______

## The diary

| # | Try | Yes / No |
| --- | --- | --- |
| R1 | In the Pebble app, *Report a bug*, then the share icon at the top: a `.zip` file is made. | |

The file holds data about your phone and watch, blood oxygen values included. Do
not attach it to a public issue. What the diary records is in the
[guide](guide.md#diary-in-the-watch-log).
