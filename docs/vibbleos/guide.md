# Using the new features

What VibbleOS changes on the watch compared with PebbleOS, and how to use it.
To put it on a watch, see [Install on a Pebble Time 2](install.md). How far each
feature was tested, and whether it is on by default, is in the
[feature list](features.md).

The entries below come from reading the code. None of these flows was tried in
the emulator or on a watch, except where an entry says so.

## Sunset to sunrise dark mode

- Where: *Settings > Themes > Dark Mode > Sunset to Sunrise*, on watches with a
  color backlight. Off by default.
- Steps: highlight the option and press Select, or tap it.
- What the wearer sees: dark theme after sunset, light after sunrise, using the
  times the phone sends. Choose *Off* in the same menu to stop.
- Picking it shows "Sunset times come from phone / Open the Pebble app to
  update" for 3 seconds.
- Open points: until the phone has sent those times, the watch uses 6:00 to
  18:00. The message does not say which of the two is in use. The message was
  seen in the emulator.

## Missing emoji

- Where and steps: nothing to do; emoji in message text that showed as empty
  boxes now draw.
- Open points: rendering not checked on a screen.

## No lone timestamp on round cards

- Where: notification detail on round watches only (not Time 2). No setting.
- What the wearer sees: no extra last page holding only the time; in that case
  the card shows no timestamp at all.
- Open points: check on round hardware.

## Microphone gain

- Where: no menu on the watch. Apps that record can set the gain; the Time 2
  default rises from 30 to 36 dB. Microphone access is granted per app in the
  phone app.
- What the wearer sees: recordings may be louder or clearer. An app choosing a
  high gain can clip loud sounds; removing its microphone permission is the only
  way to stop it.

## Button lock

- Where: *Settings > Quick Launch >* a Hold row *> Actions > Lock Buttons* (not
  offered on Tap rows), and *Settings > System > Button Lock* for Hold Duration
  (default 2 s) and Lock Combo (Back + Down, Up + Center or Center + Down; off by
  default). Once an unlock gesture exists, Auto-Lock (off by default), Applies To
  and Not While Charging appear there too.
- Steps: hold the Quick Launch gesture on the watchface, or hold the Lock Combo
  anywhere. Unlock the same way.
- What the wearer sees: "Buttons and touch locked", with the unlock gesture
  underneath, for 3 seconds and with a vibration ("Buttons Locked" on watches
  without touch). Pressing a button shows the gesture again. A reboot unlocks. To
  turn it all off, set Lock Combo and Auto-Lock to Off and remove the Quick
  Launch binding. *Toggle Auto-Lock* in Quick Launch only pauses Auto-Lock.
- Open points: setup is split between two menus, and tapping the locked screen
  shows no hint: the touch sensor is off while locked. The popups were seen in
  the emulator, after an automatic lock.

## Auto-dismiss in Quiet Time

- Where: *Settings > Quiet Time > Notifications*. Default on this fork:
  *On - Persistent* (no auto-dismiss).
- Steps: press Select to cycle *On - Persistent*, *On - Auto Dismiss*, *Off*.
- What the wearer sees: with *On - Auto Dismiss*, a notification leaves the screen
  after the usual timeout and stays in the history. *Off* hides notifications
  during Quiet Time.
- Open points: check the width and translation of the longest label.

## Music clock size

- Where: *Settings > Notifications > Clock & Music* (the "Clock Style" menu), on
  rectangular watches.
- What the wearer sees: the Music app clock follows that style. Over album art it
  is outlined and at least "Big & Bold"; without art it may use a smaller size
  than chosen to clear the artist line. *Default* restores the usual clock.

## Backlight and touch

- Where: *Settings > Quiet Time > Backlight > Light on touch*; applies when it is
  Off.
- What the wearer sees: touch never lights a dark screen, but keeps an already
  lit one on until the usual delay after the finger lifts. Touch keeps working
  for navigation.
- Open points: the menu row does not say that a lit screen stays on.

## Call Audio

- Where: on touch watches, during a call, only when the phone app reports audio
  routes such as a headset.
- Steps: tap the route button, or press Select on its action bar icon, then pick
  the phone or the headset. Back closes without changing.
- What the wearer sees: a "Call Audio" menu with the current route checked. The
  *Watch* route, hands-free answering and iOS Call Back are not in standard
  builds.
- Open points: depends on the phone app; no real call tried. For answering and
  ending calls by touch, see *Stray touch protection* below.

## Blood oxygen for apps

- Where: nothing new on screen; apps can read the latest valid value.
- The watch measures blood oxygen by itself only when *Settings > Health > SpO2*
  is On. It is Off by default.

## Blood oxygen on the watch

- Where: *Health >* the heart rate card *>* Select, then Down to the last page.
- Steps: first turn on *Settings > Health > SpO2* (Off by default; Health
  Tracking must be on too). Wear the watch and keep still: a reading is taken
  every 10, 30 or 60 minutes, as set in *SpO2 Monitoring*.
- What the wearer sees: the last reading and its time. *No data available*
  before the first reading, after a restart or after 24 hours without one;
  *SpO2 off* while SpO2 is off.
- There is no history and no on-demand measurement. It is not a medical device.
- Usability check: the two empty states were seen in the emulator; the page with
  a value only in tests, never in the emulator or on a watch.

## Shake to close

- Where: *Settings > Notifications > Shake to Close*, off by default.
- Steps: with a notification pop-up on screen, shake the wrist twice within a
  second and a half.
- What the wearer sees: the pop-up closes, as with Back. The notification is not
  dismissed on the phone and stays in *Notifications*. Calls, alarms and the
  actions menu are not affected.
- Shakes in the first 1.5 seconds after a notification shows are ignored, so
  that raising the wrist to read it does not close it. *Settings > System >
  Debugging > Motion Sensitivity* changes how hard the shake must be.
- Usability check: tests and emulator; not tried on a real watch.

## Gentle wake

- Where: *Alarms >* an alarm *> Gentle Wake*. Set per alarm, off by default.
- Steps: select the item to switch it on or off; keep Vibration on.
- What the wearer sees: at the alarm, the same vibration pattern starts at 25%
  strength and reaches full strength in 2 minutes. Sound is unchanged; low power
  mode skips the ramp.
- With Vibration off, *Gentle Wake* is not listed (seen in the emulator). Its
  setting is kept and comes back with Vibration.
- Open points: the ramp itself was not tried, and the 2 minutes are not explained
  on the watch.

## Smart alarm fixes

- Where and steps: smart alarms work as before.
- What the wearer sees: with activity tracking off, the alarm rings at its set
  time and is shown as a basic one: titled "Alarm" in the timeline, without the
  smart icon in Alarms. Turn tracking on again and it is a smart alarm as before.
  *Convert to Basic Alarm* stays in its menu. Both states of the list and the
  timeline were seen in the emulator.
- Open points: if tracking is switched while the watch is on the charger, the
  timeline may keep the old title until the alarms are next rebuilt.

## Full caller name

- Where: incoming call screen. No setting.
- What the wearer sees: the full name when it fits (smaller font or two lines),
  otherwise first name and initials as before.
- Open points: visual check still to do.

## Launcher memory fix

- No effect on use.

## Next notification peek

From reading the code and from emulator captures (`4d0f7aadf`).

- Where: notification pop-ups and notification cards in Notifications (including
  groups), on rectangular screens such as Time 2. No setting. Round screens are
  unchanged.
- Steps: press Down, or swipe up, as usual.
- What the wearer sees: the banner of the next notification peeks in at the
  bottom with a down arrow. When the current one fits on the screen, it shows
  without scrolling, and one press of Down opens the next.
- Open points: not tried on a watch.

## Larger emoji

From emulator captures (`d81cb936f`).

- Where: notifications with *Settings > Display > Text Size > Larger*, while
  *Settings > Notifications > Text Size* is *Same as System* (the default). If
  the wearer changed the latter, that choice applies to notifications instead.
- Steps: nothing to enable; choose that text size and open a notification.
- What the wearer sees: in large text, many emoji are now as big as the words.
  Colored and Pebble-style emoji stay at 28 pt next to the new 36 pt ones; both
  are readable.
- Limits seen on captures of this build:
  - the skin tone of a thumbs up is lost;
  - a family shows as three separate faces;
  - the rainbow flag shows as a white flag followed by a rainbow;
  - the national flags tried show as a plain white flag;
  - a keycap such as 1️⃣ shows as the digit 1.

## Flags at a line end

- Where: any message text with a flag emoji.
- What the wearer sees: a flag near the end of a line no longer leaves a piece
  of the next word drawn twice, or a second flag.
- Still the same: the other flag limits listed under
  [Larger emoji](#larger-emoji).
- Usability check: passed on emulator captures at the normal and largest text
  size; not tried on a watch.

## Charge limit

Never tried on a real charger.

- Where: *Settings > System > Charge Limit*.
- Steps: choose *Off* (the default), *80%* or *90%*. A phone app may set any
  level from 50 to 95%, but no released app does yet.
- What the wearer should see: on the charger, charging stops at the chosen
  level and the watch runs from USB power. The charging screen goes away and
  nothing else says that the limit is holding the charge. Charging resumes when
  the level drops below the limit.
- Turning the limit on while the battery is already above it stops the charge
  at once.
- If charging seems to stop early, check this setting first.
- Unplugging, switching the watch off or restarting it lets the charger go, so
  the next charge starts normally.
- Limits: the battery percentage is an estimate that is corrected by full
  charges, so with the limit always on it may drift. Turn the limit off and
  charge to 100% now and then.
- Usability check: passed on the code and emulator captures at the normal and
  largest text size; charging itself not tried.

## Compass and battery percentage

No control changes.

- The compass waits for the sensor to finish measuring before reading it. Try it
  in a compass app: it has not been tried on a watch.
- The battery percentage may read slightly differently from earlier versions,
  because its timing now keeps fractions of a second. With a
  [charge limit](#charge-limit) always on, it can also lose precision.

## Call app

From reading the code at `d81cb936f`. It is **not in the standard firmware**.

- Where: *Call* in the app list, only in builds with
  `CONFIG_EXPERIMENTAL_FEATURES`. *Settings > System > Debugging > Hands-free
  Calls* is off at first: turn it on, or the app only asks to enable it.
- Steps: pick a favourite, which opens the confirmation directly, or choose
  *Dialpad*, type the number and choose *Review*. Then confirm with *Call*. Back
  or a right swipe goes back.
- What the wearer sees: the number to check before anything is dialled. The
  *Call* button appears after "Connecting..." ("No connection" if the phone does
  not answer), then the call screen shows "Dialing...".
- Open points: no call has been tried, on a phone or on a watch.

## Design corrections

From reading the code at `74160ee5c`, emulator captures and tests. Nothing was
tried on a watch, the new texts are in English only, and neither round screens
nor the JavaScript error were evaluated. There is nothing to enable.

- **App download errors:** two lines, cause then remedy, for example "No phone
  reply / Check phone" or "Transfer failed / Try again".
- **Health detail:** open the activity, sleep or heart rate detail. A missing
  figure reads "No data available" or "Tracking off". The summary card still
  shows a dash, and "Tracking off" on activity rarely appears.
- **Dark theme:** the factory reset confirmation, the notification group header
  and download errors are readable.
- **Shutdown and Auto-Lock:** small screens with large text ask "Shut down?";
  Time 2 keeps the full question. The setup hint reads "Add Lock Buttons to Quick
  Launch".
- **Weather:** swipe right to go back.
- **Workout:** on a detected workout, the three dots on the Down side open the
  manual choice. Swipe right cancels the countdown.
- **Alarm:** when dismissing deletes the alarm, "Alarm Deleted" shows a shredder
  instead of the star.
- **Known limits:** see the [visual review notes](design/Review-notes.md), which also covers Italian on
  small screens.

## Stray touch protection

From reading the code at `c1a1bb315`. The shutdown, clear history, download and
call screens were also tried in the emulator with injected taps, swipes and button
presses.

- Where: on touch watches such as Time 2, with touch navigation on. No setting of
  its own.
- *Settings > System > Shut Down* and *Clear All* in Notifications: by touch,
  only a tap on the check icon on the right confirms. A tap elsewhere or a left
  swipe does nothing; a right swipe still cancels. Buttons work as before.
- App download: while it runs, taps and swipes do nothing; Back, Up or Select
  cancels. Once it has finished or failed, touch works as before.
- Incoming, outgoing and active calls: only a tap on an icon on the right acts,
  including the X that ends the call. Swipes do nothing. Buttons work as before.
- Missed call notice: a right swipe still closes it, as Back does.
- Ringing alarm: unchanged, buttons only.
- Limits: nothing on screen says that a tap or swipe was ignored. The missed call
  notice, the ringing alarm and touch after a download ends were not tried in the
  emulator. Nothing was tried on a watch, so how easy the icons are to hit is
  still to be checked.
