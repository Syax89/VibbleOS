# Using the new features

What VibbleOS changes on the watch compared with PebbleOS, and how to use it.
To put it on a watch, see [Install on a Pebble Time 2](install.md). How far each
feature was tested, and whether it is on by default, is in the
[feature list](features.md).

The entries below come from reading the code. None of these flows was tried in
the emulator or on a watch, except where an entry says so.

A build of the [1.0.0](release-notes.md) code was later tried on a Pebble Time 2
and reported to work, without checking features one by one: the "not tried on a
watch" notes below still apply, except where an entry says otherwise.

**Menu paths and screens here follow `main`, that is the coming 1.0.1, which is
not released yet.** If you have 1.0.0, see [Menus in 1.0.1](#menus-in-101) for
where things were.

## Menus in 1.0.1

*Settings* now lists, in this order: *Buttons & Gestures*, *Quick Actions*,
*Display*, *Notifications*, *Quiet Time*, *Health*, *Sounds & Haptics*,
*Timeline*, *Date & Time*, *Bluetooth*, *Battery*, *System*.

| 1.0.0 | 1.0.1 |
| --- | --- |
| *Quick Launch* | *Quick Actions* |
| *System > Button Lock* | *Buttons & Gestures > Button lock* |
| Touch settings and *System > Debugging > Motion Sensitivity* | *Buttons & Gestures* |
| *Themes* (dark mode, accent colour) | *Display* |
| *Display > Backlight* and *Backlight Settings* | *Display > Light preset* and *Light settings* |
| Backlight *Timeout* | *Light duration* |
| *Quiet Time > Backlight* | *Quiet Time > Light While Silent* |
| *Notifications > Timeout* and *Backlight* | *Notification duration* and *Notification Light* |
| *System > Charge Limit* and *Stand-By Mode* | *Battery* |
| *System > Debugging > Sleep Algorithm* | *Health > Sleep detection* |
| *System > Debugging > Hands-free Calls* | *System > Developer > Calls* |
| *System > Certification* | *System > Information > Certification* |

Some entries that depend on another setting are now always listed, with the
reason under the name, for example *Set unlock first*, *Turn touch on first* or
*Needs health tracking*. Choices you made before stay.

*Quick Actions* is on the first *Settings* page and has left *Buttons &
Gestures*, whose first row is now *Button lock*. In *Quick Actions*, gestures
with an action come first, then the empty ones. Choosing a gesture opens its
action or app list directly, titled with the gesture, and the last row
(*Choose an app…* or *Choose an action…*) switches to the other list. Choosing
a target returns to the gesture list.

*Settings* reopens on the last top-level entry used, until a restart. If you
open the app list from the watchface less than 60 seconds after you left it, it
keeps its position; after that it starts from the top. Going back from an app
keeps the position. A restart also starts from the top. If an app such as Music
or Workout moves to the top while in use, the selection follows it.

The notice shown the first time you long press a button is now titled *Quick
Actions*, like the menu.

Many entries were also renamed, so that they say what they do:

| 1.0.0 | 1.0.1 |
| --- | --- |
| *Health Tracking*, *HR Monitoring* (*Disabled*) | *Health tracking*, *Heart rate checks* (*Never*) |
| *HR During Activity* | *Active heart rate* |
| *SpO2*, *SpO2 Monitoring* | *Oxygen*, *Oxygen checks* |
| *Sleep Algorithm*: *Kraepelin*, *van Hees* | *Sleep detection*: *Movement*, *Wrist still* |
| *Stand-By Mode* | *Still mode* |
| *Hold Duration*, *Lock Combo*, *Applies To* | *Hold to unlock*, *Unlock combo*, *Auto-lock when* |
| *Privacy Lock*; action *Lock Buttons* | *Hide notifications*; *Lock now* |
| *Wake on touch*, *Ambient Sensor*, *Dynamic Backlight* | *Light on touch*, *Light sensor*, *Auto brightness* |
| *Motion Sensitivity*, *Touch Navigation* | *Shake sensitivity*, *Touch gestures* |
| *Unassigned*, *Debugging* | *No action*, *Developer* |
| Quiet Time *Manual*, *Calendar Aware*, *Interruptions* | *Silence now*, *Calendar events*, *Exceptions* |
| Notification *Filter*, *Clock Style* | *Alerts*, *Text style* |
| Timeline *Quick View*, *Timing* | *Event preview*, *Notify before* |
| Bluetooth *Forget*; notification list *Clear All* | *Unpair phone*; *Clear history* |
| Notification actions *Dismiss*, *Dismiss All* | *Dismiss on phone*, *Dismiss all* (they act on the phone too) |
| Quick Actions *Toggle Backlight*, *Toggle Auto-Lock*, *Toggle Touch*, *Toggle Airplane Mode* | *Backlight on/off* (*Retroill. sì/no*), *Auto-lock on/off* (*Blocco auto sì/no*), *Touch on/off* (*Tocco sì/no*), *Airplane mode on/off* (*Modalità aereo sì/no*) |

The menus were checked with automated tests and emulator captures, not on a
watch.

## Notices that stay

- Where: the notices you get when you switch *Still mode* on or pick *Sunset
  to Sunrise*, and the results of [Measure heart rate now](#measure-heart-rate-now).
- What the wearer sees: the notice stays until you close it, instead of leaving
  after a few seconds. Center (the check) or Back closes it; Up and Down scroll
  a text longer than the screen.
- By touch, a tap on the text now does what the check does, on every notice of
  this kind, including older first-time hints. On the *Event preview* first-time hint
  the check opens its settings. *Shut Down* and *Clear history* still need a tap
  on the check icon.
- Open points: seen in the emulator and in tests; not tried on a watch.

## Pairing again

If you tapped *Forget* on the phone but the watch still remembers it, pairing
again is ignored: the watch only accepts a new bond when it is open to pairing,
to protect it from nearby devices. On the watch open *Settings > Bluetooth*, tap
the phone's name, choose *Unpair phone* and close "Done" with the check. Then
tap *+* in the Pebble app and pair again. This comes from the code and has not
been tried on a watch.

## Hold on the watchface

- Where: the watchface, on touch watches such as Time 2. **On by default**, and
  it opens the app menu (*App list*).
- Steps: keep one finger still on the watchface for about 0.8 seconds. Lifting it
  earlier, moving it or pressing a button cancels.
- What the wearer sees: a small ring near the bottom edge fills while the
  finger rests; lifting or moving early hides it. At the end, a short vibration,
  then the chosen action. The first time, "Hold on the watchface to open" and
  the name of the action shows for 3 seconds.
- Change it: *Settings > Quick Actions > Long touch*. The list opens directly,
  titled *Long touch*: the actions list (which holds *App list*) or the apps
  list depends on what is bound now, and the last row, *Choose an app…* or
  *Choose an action…*, switches lists. *No action*, at the top, turns it off;
  the *Quick Actions* row then reads *No action*. Gestures already assigned an
  action are listed before the empty ones. The old inert *Nothing* action is no
  longer listed: a gesture still bound to it reads *No action* and does nothing.
- It does nothing while *Touch* is off, on the dark idle watchface (wake
  the screen first), while buttons are locked or *Hide notifications* is at
  work, in low power mode, or over a pop-up that takes input.
- Open points: not tried on a watch, so it is not known how easily it starts by
  accident, or how it behaves with a watchface that uses touch itself.

## Sunset to sunrise dark mode

- Where: *Settings > Display > Dark Mode > Sunset to Sunrise*, on watches with a
  color backlight. Off by default.
- Steps: highlight the option and press Select, or tap it.
- What the wearer sees: dark theme after sunset, light after sunrise, using the
  times the phone sends. Choose *Off* in the same menu to stop.
- Picking it from another mode shows "Uses phone sunset times. / Default:
  6:00–18:00. / Update via Pebble app.", which [stays until you close
  it](#notices-that-stay). Until the phone has sent its times, the watch uses
  6:00 to 18:00.
- Open points: nothing on screen says which of the two is in use. The message
  was seen in the emulator.

## Dark mode dialogs and windows

- Where: no new setting. It appears in dark mode (*Settings > Display > Dark
  Mode*, set to *On*, *Time range* or *Sunset to Sunrise*). Dark mode is off by
  default, so nothing changes until you turn it on.
- What the wearer sees: notification dismissal, result and notice dialogs,
  progress windows and their transitions are black instead of gray. Vector
  icons swap black and white. The charging pop-up, the first low battery
  warning, the first *Event preview* hint, the No Music screen and app
  loading follow the theme too. Light mode is unchanged, and apps keep their
  own colors.
- Open points: read from the upstream change and its emulator screens on smaller
  watches; not seen in the emulator or on a Time 2 here, at normal or large
  text. It adds no screen-on time or power cost.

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

- Where: *Settings > Quick Actions >* a Hold row *> Lock now* (not offered on
  Tap rows; use *Choose an action…* if the gesture opens an app), and
  *Settings > Buttons & Gestures > Button lock* for *Hold to unlock* (default
  2 s) and *Unlock combo* (Back +
  Down, Up + Center or Center + Down; off by default). *Auto-lock* (off by
  default) is listed there too and says *Set unlock first* until an unlock
  gesture exists. *Auto-lock when* (*General use*, *Workout* or *Always*) and
  *Not while charging* appear once *Auto-lock* is set.
- Steps: hold the button bound to *Lock now* on the watchface, or hold the
  unlock combo anywhere. Unlock the same way.
- *Long touch* can be bound to *Lock now* too. It locks once one of those two
  unlock gestures is set, but it cannot unlock, because locking turns touch
  off.
- What the wearer sees: "Buttons and touch locked", with the unlock gesture
  underneath, for 3 seconds and with a vibration ("Buttons Locked" on watches
  without touch). Pressing a button shows the gesture again. A reboot unlocks. To
  turn it all off, set *Unlock combo* and *Auto-lock* to *Off* and remove the
  Quick Actions binding. *Auto-lock on/off* (*Blocco auto sì/no*) in Quick
  Actions only pauses it; choosing a duration (or *Off*) in *Button lock >
  Auto-lock* resumes it.
  Without an unlock gesture it shows "Add Lock now to Quick Actions" for
  3 seconds.
- To also keep notifications off the locked screen, see
  [Hide notifications](#hide-notifications).
- Open points: setup is split between two screens, and tapping the locked screen
  shows no hint: the touch sensor is off while locked. The popups were seen in
  the emulator, after an automatic lock.

## Hide notifications

Called *Privacy Lock* in 1.0.0.

**This is not security.** There is no PIN. Pressing a button shows how to unlock,
anyone who reads that can unlock, and a restart unlocks. It keeps notifications
away from a passing glance, not from someone who wants to read them.

- Where: *Settings > Buttons & Gestures > Button lock > Hide notifications*,
  **off by default**. The row says *Set unlock first* until an unlock gesture
  exists: an unlock combo, or *Lock now* in Quick Actions.
- Steps: switch it *On*, then lock the watch as for the
  [button lock](#button-lock). Turning it on shows "Notifications hidden while
  locked / Auto-Lock makes it lock by itself" for 3 seconds.
- What the wearer sees while locked: a new notification or reminder does not pop
  up, vibrate or light the screen. A pop-up already on screen goes away when you
  lock. All of them stay in *Notifications*, to read after unlocking.
- **Still shown:** incoming calls, with the caller, and alarms. The watchface
  stays visible with whatever it shows, including the Timeline event preview.
- With *Auto-lock* on, a notification on screen no longer delays it. Once the
  watch has locked, notifications stop announcing themselves until you unlock.
- Turn it off in the same row. Removing the last unlock gesture unlocks the watch
  and turns the option off.
- Usability check: passed on the code and emulator captures, where a locked
  watch showed no pop-up and kept the notification. Calls, alarms and
  *Auto-lock* with it on are still to be tried, and nothing was tried on a
  watch.

## Auto-dismiss in Quiet Time

- Where: *Settings > Quiet Time > Notifications*. Default on this fork:
  *On · You close it* (no auto-dismiss).
- Steps: press Select to cycle *On · You close it*, *On · Closes by itself*,
  *Off*.
- What the wearer sees: with *On · Closes by itself*, a notification leaves the
  screen after the usual timeout and stays in the history. With *On · You close
  it* it stays on screen until you close it. *Off* hides notifications during
  Quiet Time.
- *Silence now*, the first row of *Settings > Quiet Time*, reads *On* also when
  a schedule or a calendar event started Quiet Time. Selecting it switches what
  is in effect now; your schedules and *Calendar events* setting stay as they
  are.

## Music clock size

- Where: *Settings > Notifications > Clock & Music* (the *Text style* menu), on
  rectangular watches.
- What the wearer sees: the Music app clock follows that style. Over album art it
  is outlined and at least *Big*; without art it may use a smaller size
  than chosen to clear the artist line. *Default* restores the usual clock.

## Notification actions

- On an incoming notification, press Select for actions or hold it for two
  seconds to dismiss all eligible alerts, including on the phone. Press Back
  to close the window. Clearing history is a separate action.
- When muting an iPhone app, the watch shows *Muted* only after it saves the
  preference. If saving fails, it shows *Failed* and leaves the alert available
  to retry. The watch does not wait for confirmation from the phone.

## Watchface notification strip

From the design note for PebbleOS issue 3505.

- Where: *Settings > Notifications > Watchface Strip* (*Striscia sul quadrante*).
  **Off by default.** When it is switched on, a notice says: *Notifications
  slide up on the watch face. Tap to open, Back to hide.* (*Le notifiche
  compaiono in basso sul quadrante. Tocca per aprire, Indietro per nascondere.*)
  It appears every time the setting is switched on.
- What it does: while the watchface is showing, a new phone notification slides
  up as an opaque strip at the bottom instead of taking over the whole screen.
  It uses the app colour and tiny icon, with the sender in Gothic 24 Bold and
  the first line below in Gothic 18. Without a sender it uses the title,
  then the app name. If only the title and app name arrive, the second line
  shows the app name only if different. Long text ends in an ellipsis. With the largest notification text size
  the strip is taller.
- Controls: Up, Down, Select or a tap on the strip opens the full notification
  from the start, without vibrating or lighting the screen again. Back or a
  right swipe on the strip hides it; the message stays in history. If ignored,
  it hides after *Notification duration* (3 minutes by default); with *Until
  closed* (*Fino a chiusura*) it stays until closed or opened. A new
  notification replaces it and restarts the time.
- While the strip is visible, the watchface is told how much room is free and
  Timeline Peek is paused.
- Inside an app, notifications still open full screen. Calls, alarms, Quiet
  Time and *Hide notifications* keep their usual behaviour.
- Open points: targeted unit tests (21/21 with the notification and preferences
  tests) and the `obelix@pvt` build pass on Mac Studio; it was not seen in the
  emulator or tried on a watch. The 231 ms Moook slide is the proposed timing,
  not measured. Round screens
  were not evaluated; watchfaces that ignore the free area may have the clock
  partly covered. Power use was not measured. The phone app has no row for
  *Watchface Strip* yet; set it on the watch.

## Backlight and touch

- Where: *Settings > Quiet Time > Light While Silent > Light on touch*; applies
  when it is Off.
- What the wearer sees: touch never lights a dark screen, but keeps an already
  lit one on until the usual delay after the finger lifts. Touch keeps working
  for navigation.
- Open points: the menu row does not say that a lit screen stays on.


## Call light separate

- Where: *Settings > Notifications > Call Backlight* (*Luce chiamate*), right
  below *Notification Light* (*Luce notifica*). Tap it or press Center to switch
  between *On* and *Off*.
- What it does: only incoming calls use this choice; notifications still follow
  *Notification Light*. With *Call Backlight* off a call does not light the
  screen; vibration, Quiet Time and the other call behaviour do not change.
- Default: *On*, because calls already light the screen today. If you had turned
  *Notification Light* off, calls light the screen again until you turn *Call
  Backlight* off too. With no vibration selected, a call lights the screen once.
- Limit: the phone app does not know this setting yet; there is no row for it
  there, and a saved phone setting applies only to notifications. Set it on the
  watch.
- Open points: read from the upstream change and its tests; not tried in the
  emulator or on a Time 2. No power use while idle; a call that now lights the
  screen costs one screen-on like any other.


## Backlight colour

- Where: *Settings > Display > Backlight Color* (*Colore luce*), on watches
  with a colour backlight such as Time 2. On watches without colour this row
  does not appear. *Light settings*, just before it, is listed only with the
  *Advanced* light preset.
- Steps: open *Color* (*Colore*) to pick one of 12 colours: red, orange,
  yellow, lime, green, cyan, blue, purple, magenta, pink, warm white or cool
  white. Tapping or pressing Center chooses it and lights the screen in that
  colour at once. Entering and leaving without choosing changes nothing.
- Night colour: *Use night colour* (*Usa colore notte*) is *Off* by default.
  Turn it on: if the night colour is still the same as the day colour, the watch
  immediately opens *Night Color* (*Colore notte*). Choosing a colour different
  from the day colour turns the setting on; going back without choosing leaves
  it *Off*. With it on, *Night Color*, *Colour change* (*Passaggio colore*, see
  [Night colour fade](#night-colour-fade)) and *Night start-end* (*Inizio-fine
  notte*, for example 18:00 - 6:00) appear; *Night start-end* uses the same
  start/end selector as other schedules. Turning the day colour to the same
  colour as the night colour turns *Use night colour* off.
- Limits: a colour set from the phone outside these 12 shows as *Custom* (*Su
  misura*); from the watch only the 12 are offered. Existing colours and night
  hours are unchanged by the update.
- Open points: read from the upstream change and its tests; not tried in the
  emulator or on a Time 2, at normal or large text. The row uses no power until
  the light is on and does not lengthen a light; whether a mixed colour draws
  more current than a pure one is not measured.

## Motion light

- Where: *Settings > Display > Wake on motion* (*Luce al movimento*), visible
  with every light preset. **On by default**, also in *Standard*, *Battery
  Saver* and *Max Brightness*. Turning it off does not change the light preset,
  and choosing a preset does not turn it back on. With *Backlight* off the row
  still shows the choice and adds the reason: *On · light off* (*Sì · luce
  spenta*) while on, *Off* (*No*) while off.
- Change it: open the row. The first line turns motion light on or off; while it
  is on, *Night off* and *Night hours* are listed below.
- What it does: a wrist movement lights the screen. In the experimental
  options it uses the wrist-tilt detector, at 26 Hz (turn the wrist: a shake
  does not light the screen); in normal builds it uses the shake detector and
  *Shake sensitivity*. With the experimental options *Shake sensitivity* keeps
  its chosen value and adds the note *not for the light* (*non per la luce*),
  for example *Medium-High · not for the light* (*Medio-alto · non per la
  luce*).
- Night hours: *Night off* (*Non di notte*) is on by default, from 22:00 to
  07:00 local time; the Display row reads *On · no 22-07* (*Sì · no 22-07*),
  and with minutes, for example, *On · no 22:30-07:00*. *Night hours* (*Orari
  di notte*) opens a screen titled *Night off* with *From* (*Da*) and *To*
  (*A*) to change the two hours. Turn *Night off* off to allow motion at night.
  Changing these hours does not change the light preset.
- While asleep: motion does not light the screen when the activity service
  reports light or restful sleep. Buttons, touch and other light sources still
  work. The sleep state updates every few minutes; if activity tracking is off,
  only the night hours apply.
- When blocked: with *Backlight* off, during the night hours, while asleep or
  in Quiet Time without *Light While Silent*, the watch stops asking the motion
  sensor for events. It checks again on setting changes and every minute for the
  night hours and sleep state; shake gestures and step counting are unchanged.
- Quick Actions: *Wake on motion* (*Luce al movimento*) asks before switching
  and says when the light is blocked (*light off*, *night off*, *asleep* or
  *Quiet Time*).
- Brightness: all three presets now follow the room with the light sensor, from
  a dim floor in the dark up to the preset's cap in a bright room. It is read
  each time the screen lights, not changed while the screen stays on.
- Limits: not tried on a watch yet. The motion detector in experimental builds
  is still a trial; the night window is a fixed pair of times, not sunrise and
  sunset, and changing it on the phone app is not supported.

## Night colour fade

- Where: *Settings > Display > Backlight Color > Colour change* (*Colore luce >
  Passaggio colore*), between *Night Color* and *Night start-end* when *Use
  night colour* is *On*. Tap it or press Center to choose.
- *Instant* (*Istantanea*): the default, as before. The colour switches at the
  hours set in *Night start-end*.
- *Gradual* (*Graduale*): blends from the day colour to the night colour over
  one hour centred on each night-hours boundary: 30 minutes before the
  boundary, halfway at the exact time, and the night colour 30 minutes after.
  It uses *Night start-end*, not the real sun.
- *Sun Position* (*Posizione del sole*): follows the sun's height within 6°
  above and below the horizon, using the location already sent by the phone for
  weather. It does not ask for a new location or turn on GPS. Without a current
  location it falls back to the *Gradual* blend around *Night start-end* and the
  row shows *Needs location* (*Serve posizione*). When the phone sends a
  location, the light switches to the sun on its own.
- Layout: with *Use night colour* on, the *Backlight Color* page has five rows
  and scrolls; *Colour change* sits between *Night Color* and *Night start-end*.
- Power: with the light off there is no extra timer or wake; with *Use night
  colour* off the row is hidden and nothing runs. While the screen is held on
  with *Gradual* or *Sun Position*, the colour is calculated once a minute and
  the LED is written only if it changed. Normal timed wakes are too short for
  this and keep the existing behaviour. *Instant* uses the two existing sunrise
  and sunset timers. No extra screen-on time; power was not measured.
- Limits: *Sun Position* uses the current weather location, not a forecast.
  Blending runs only between the chosen day and night colours; the circadian
  mode (keyframes and a daily schedule editor, upstream PR 3521) is not in
  this change.
- Open points: read from the upstream change and its tests; only unit tests so
  far, not tried in the emulator or on a Time 2, at normal or large text. The
  choice menu width with *Posizione del sole* is per UX measurement, not a
  Time 2 capture. The phone app has no known row for *Colour change*; set it on
  the watch and check that a phone save does not undo it.

## Call Audio

- Where: on touch watches, during a call, only when the phone app reports audio
  routes such as a headset.
- Steps: tap the route button, or press Select on its action bar icon, then pick
  the phone or the headset. Back closes without changing.
- What the wearer sees: a "Call Audio" menu with the current route checked. The
  *Watch* route, hands-free answering and iOS Call Back are not in standard
  builds.
- Open points: depends on the phone app; no real call tried. For answering and
  ending calls by touch, see [Stray touch protection](#stray-touch-protection).

## Blood oxygen for apps

- Where: apps can read the latest valid value. To see it on the watch, read
  [Blood oxygen on the watch](#blood-oxygen-on-the-watch).
- The watch measures blood oxygen by itself only when *Settings > Health >
  Health tracking* and then *Oxygen* are on. Both are off by default.

## Heart rate in manual workouts

**A workout you start by hand records no heart rate until you turn it on.** This
is a change: before, the sensor ran for every manual workout.

- Where: *Settings > Health > Active heart rate*, **off by default**. While
  *Health tracking* is off the row cannot be changed and says so.
- Steps: turn on *Health tracking*, then *Active heart rate*, before you start
  the workout. If you had already turned it on, it stays on.
- On `main` the row then reads *Off · pulse hidden*. The first time you open
  *Workout* with it off, a notice says "Heart rate is hidden. Turn on Active
  heart rate in Settings > Health." It shows once, not at every workout.
- With it off: the workout does not run the sensor, the screen leaves the heart
  rate out, and no reading counts towards the workout, not even the periodic
  ones of *Heart rate checks*. Those go on as usual outside the workout.
- With it on: the workout screen shows the heart icon and BPM as before. The
  sensor runs more, so it uses more battery; the difference was not measured.
- From reading the code and its tests: the readings taken during a workout also
  enter the day's heart rate chart and time in zones in *Health*. This was not
  checked on a watch.
- Automatically detected activities already followed this setting.
- Usability check: passed on the code and emulator captures; not tried on a
  watch.

## Workout types

In 1.0.1 *Workout* (*Allenamento*) offers eight more types: *Cycling*,
*Strength*, *Swimming*, *Skiing*, *Pickleball*, *Tennis*, *Boxing* and *Rowing*
(*Ciclismo*, *Forza*, *Nuoto*, *Sci*, *Pickleball*, *Tennis*, *Boxe*,
*Canottaggio*).

- Steps: open *Workout*, move through the types with Up and Down (or swipe up
  and down), press Select. The types you started most recently come first, and
  a short bar shows where you are in the list.
- While *Swimming* is running the screen ignores touches: use the buttons.
  It counts arm strokes instead of steps.
- On a touch screen, a finger held still pauses or resumes, with a vibration.
  While paused, holding it on the icons at the side does not resume.
- Without *Active heart rate* (see above) calories are an estimate from the
  type of exercise. The types that are not on foot show no distance or pace.
- After a workout of at least one minute, open the activity card in *Health*
  (Select) and scroll down to *TODAY'S WORKOUTS* (*ALLENAMENTI DI OGGI*): the latest ones of the
  day. The page is there only when there is at least one.
- The official phone app doesn't know the new types and leaves them out.
- From reading the code and its tests; not tried in the emulator or on a watch.

## Blood oxygen on the watch

- Where: a card of its own in *Health*, marked by the turquoise octagon with
  lungs. From the first card press Up twice, or Down twice after opening Health
  from the launcher. The card is listed also while *Oxygen* is off, with a dash
  and *Oxygen · Off* (*Ossigeno · Spento*).
- Steps: first turn on *Settings > Health > Health tracking*, then *Oxygen*.
  Both are off by default. Wear the watch and keep still: a reading is taken
  every 10, 30 or 60 minutes, as set in *Oxygen checks*.
- A timed reading can take up to two minutes, with the red light on the back:
  the first usable value often comes late. After readings that find nothing the
  watch waits longer (up to four times your choice, at most an hour) and goes
  back to it at the first good one. It stops early if you start walking or an
  app asks for live heart rate. Regular heart rate readings wait for it to end.
  Longer readings use more battery than before when they succeed: 30 minutes is
  the lighter choice. The effect on battery is not measured.
- What the wearer sees: the last reading as a big percentage, with *Oxygen* and
  the time below it. A reading from before midnight says *Yesterday* (small
  screens leave out the time there). A dash with *Oxygen · No data* before the
  first reading or after 24 hours without one. The reading survives a restart.
- **Detail screen:** tap the card or press Select; Back returns. It shows the
  last reading and its time, a chart of today's readings, the lowest and highest
  and how many there are. With one reading or none it says why there is no chart.
- **Turn on oxygen:** while oxygen is off the detail shows a dash instead of
  the last reading, says so, and the button
  reads *Turn on oxygen* (*Attiva ossigeno*); pressing Select or tapping it turns
  oxygen monitoring on, then the button reads *Measure oxygen*. Turning it on in
  Settings or from that button shows a short notice: a reading can take up to 2
  minutes, and after an empty check the next one waits longer.
- **Measure oxygen:** on the detail screen press Select or tap *Measure oxygen*,
  with the watch worn snugly and the charger unplugged, and keep your arm still.
  "Measuring…" shows with the lungs icon for at most two minutes (a trial
  length), with a bar above *Tap to cancel* that fills as the measurement runs and
  reaches full at the time limit (120 s).
  Select (the X) or Back cancels, and the button then reads *Measurement
  cancelled* for 2 seconds. The measurement ends at the first reading the sensor
  is confident about and shows it as "Reading complete" with the percentage.
  [It stays until you close it](#notices-that-stay). With no usable reading:
  "Could not measure". With the charger plugged in nothing is measured and a
  notice says why. With oxygen off the page says so and offers to turn it on.
- **Uncertain reading:** if the measurement ends on a value the sensor is less
  sure about, it shows as "Uncertain reading" ("Lettura incerta") with the
  percentage, "Keep still and try again." and a warning icon. It is shown only
  at the end, not while measuring. The value still goes into the card and
  today's chart. Not tried on a watch.
- If it fails, keep still and try again. On the one Time 2 tried, a reading came
  out only on the fourth attempt, and the cause is not known.
- The history covers today only and starts again at midnight. **It is not a
  medical device.**
- **Not in the phone's health apps:** the watch puts blood oxygen in the
  per-minute activity records it sends to the phone, but the Pebble phone app
  does not read that value. It writes steps, heart rate, sleep and workouts to
  Apple Health and Health Connect, not blood oxygen. Checked in the app's
  public code of 22 December 2026, not on a phone.
- *Still mode* (*Settings > Battery*, on by default) stops the automatic
  readings after about 30 minutes without movement, so gaps are expected. From
  reading the code, not checked on a wrist.
- A timed reading is also put off while you walk or while the watch seems off
  the wrist, and while it is nearly flat (screen up or down) with no recent heart
  rate reading saying that it is worn, so the card can stay on *Yesterday*.
  *Measure oxygen* does not wait for these. From reading the code.
- Usability check: the card without a reading and the order of the cards were
  seen in Italian in the emulator; the chart only in automated screen tests with
  sample values. On a Time 2, the card once stayed on *Yesterday* (cause not
  confirmed) and *Measure oxygen* gave a reading on the fourth attempt. The
  other states were not checked on a watch.

## Daily step summary

Look in Timeline at the usual time (8:30 pm by default). The daily entry
appears there even if activity alerts are off and even while you are walking.
It needs *Health tracking* on, steps today and steps recorded on at least one
earlier day.
The alert itself is a pop-up and needs activity alerts on. They are off by
default; there is no switch on the watch, so turn them on in the phone app.
At 40 steps a minute or more, the alert waits for five consecutive minutes
at a slower pace. It then shows the current step count. You can *Remove* the
Timeline entry to skip the waiting alert.

A restart keeps the alert for today and starts the five minutes over. It
expires at local midnight. If the watch was off at the scheduled time, it
does not send a catch-up alert. This change adds no setting or gesture.
Checked in code and unit tests only.

## Sleep and heart rate

- Nothing new to turn on. It works when *Settings > Health > Health tracking* is
  on and *Heart rate checks* is not *Never*; with *Never*, sleep is tracked
  as before.
- What changes: a good heart rate reading proves the watch is worn, so a very
  still night or long nap is less likely to be thrown away as if the watch were
  on a table. Start and end of sleep are still decided by movement alone, and
  blood oxygen is not used. Only the watch's own timed readings and the check
  below count: a reading you start by hand, or one taken for a workout or
  another app, does not.
- **Automatic check:** when a forming sleep period has looked still and possibly
  off the wrist for 20 minutes, the watch takes one heart rate reading to see
  whether it is on the wrist. This also works during *Still mode*. There is
  no screen, setting or command for it, and it can happen while the watch lies
  on the bedside table. The green light on the back stays on for at most
  60 seconds: it stops at the first good reading, or after 40 seconds if no
  valid sample arrives. Checks are at least 30 minutes apart, and after three
  without a good reading the watch waits for strong movement. It does not run
  while charging.
- The extra readings also appear in the *Health* heart rate chart, so there may
  be a reading outside the chosen interval. To stop the checks, set *Heart
  rate checks* to *Never*; this also stops the regular heart rate readings.
- Limits: in computer simulations of the worn proof a little more time awake was
  counted as sleep. Sleep accuracy and battery use of the automatic check have
  not been measured, and it has not been tried on a wrist. Details:
  [Sleep tracking](sleep.md#heart-sensor-at-night).
- **Short naps (experimental build only):** `CONFIG_VIBBLE_NAP_HEART_RATE`,
  **off by default** and in no release; on in the trial packages from `prova27`
  on (needs `CONFIG_EXPERIMENTAL_FEATURES`), records a daytime nap of about 20 minutes or
  more when the heart rate shows the watch is worn and at least 5 beats below
  the resting value. It adds no sensor time: it uses the readings above, and
  with *Heart rate checks* set to *Never* no short nap is recorded. It changes
  what Health and the timeline show; not tried on a watch. Naps are kept out of
  the day's sleep total and deep-sleep figure, which only cover regular sleep
  like the day bar and *Last night*.

## Measure heart rate now

![Sample heart rate chart with the measure button below it](images/guide/measure-hr.png)

*Automated screen test with sample heart rates.*

- Where: *Health >* the heart rate card *>* Select or tap. The button *Measure
  HR* is under today's chart.
- Steps: wear the watch snugly, unplug the charger, then press Select or tap the
  button. Keep your arm still.
- What the wearer sees: "Measuring…" with a beating heart, for at most 45
  seconds. Select (the X) or Back cancels, and the button then reads
  *Measurement cancelled* for 2 seconds. The first good reading shows as
  "Reading complete" with the BPM; otherwise "Could not measure". Both
  [stay until you close them](#notices-that-stay).
- With the charger plugged in, nothing is measured and a notice says why. Setting
  *Heart rate checks* to *Never* stops only the automatic readings: *Measure HR*
  still works.
- The Health app no longer keeps the heart sensor on while it is open: it
  measures when you ask, and at the usual timed readings.
- From reading the code and its tests: a reading taken by hand shows as the
  latest heart rate and enters the day's chart and zones, but does not count for
  sleep.
- Usability check: passed on the code and emulator captures. **A successful
  measurement has never been seen**, because the emulator has no sensor; not
  tried on a watch.

## Last night

![Last night with both battery levels](images/guide/last-night.png)
![Last night with No data for the starting battery level](images/guide/last-night-partial.png)

*Automated screen tests with sample sleep and battery data.*

- Where: *Health >* the sleep card *>* Select or tap. It is the first page of
  the sleep detail; Down shows the pages there were before.
- What the wearer sees: how long you slept, from when to when, and the battery
  level at the *Start* and *End* of the night. It covers the sleep that ended
  today, without naps.
- *No data* replaces whatever is missing, and an older night is never shown in
  its place. The battery levels are read when the watch recognises that sleep
  started and ended, so they can be a little off. *End* is missing if the
  charger was connected during the night.
- Nothing to turn on, and no extra sensor use. With no sleep data at all, the
  detail does not open.
- Usability check: passed on automated test images with sample values. The page
  was not seen in the emulator or on a watch.

## Still mode

Called *Stand-By Mode* in 1.0.0.

- Where: *Settings > Battery > Still mode*, **on by default**. On `main` the
  row reads *On · pauses sensors*.
- What it does: after about 30 minutes without movement, the automatic heart
  rate and blood oxygen readings stop, so their charts can have gaps. The one
  exception is the [sleep check](#sleep-and-heart-rate), which can still take a
  heart rate reading.
- Moving the watch resumes the readings.
- Switching it on shows "Pauses heart rate and oxygen, except the sleep
  heart-rate check. Move to resume.", which [stays until you close it](#notices-that-stay).
- Open points: seen in the emulator, not on a wrist.

## Diary in the watch log

For testing on a wrist. There is no screen and nothing to turn on; it needs
*Health tracking*. The watch adds lines that start with `Diary:` to its own log:

- when the [sleep check](#sleep-and-heart-rate) starts, and how it ends: heart
  rate found, or not found because the watch is off the wrist or there is no
  reading;
- when a sleep period of about an hour or more is thrown away, and why: watch
  not worn, or too much movement;
- once a day, how long the heart sensor was on, how many battery points were
  used and over how many minutes of tracking, plus how long the backlight was
  lit, how long the accelerometer was active and how many times the CPU left
  its idle state. These three counters reuse the minute work already running,
  so they add no sensor and no wake-up;
- when you use [*Measure oxygen*](#blood-oxygen-on-the-watch) for blood oxygen:
  that it started, then the percentage or that there was no reading.

Every blood oxygen measurement, timed or on request, also adds lines that start with
`SpO2`: how many results the sensor gave, the last value and how sure the sensor
was, and the signal, current and gain of each light.

**The log holds no heart rate values, but it does hold blood oxygen values.**
The watch sends nothing new on its own. The log has a fixed size and overwrites
its oldest lines. The daily count starts again after a restart, and shorter
rests are not listed.

To get the log, in the Pebble app open *Report a bug* and tap the share icon at
the top: it makes a `.zip` file without sending a report. This comes from reading
the app's code and was not tried on a phone. The file also holds data about your
phone and watch, so check it before you pass it on, and do not attach it to a
public report without looking.

On a computer, `tools/night_report.py` turns that file into a short report, in
Italian: sleep thrown away and why, sleep checks, heart sensor time and battery
used, and, when present, backlight, accelerometer and wake-up counters. It needs
the `loghash_dict.json` built with the same firmware:

```
python3 tools/night_report.py report.zip --dict loghash_dict.json
```

It reads only the `Diary:` lines. The diary does not record the sleep that was
kept, nor discarded periods shorter than about an hour. Tried with made-up log
lines only.

## Shake to close

- Where: *Settings > Notifications > Shake to Close*, **off by default**.
- Steps: with a notification pop-up on screen, shake the wrist twice within a
  second and a half.
- What the wearer sees: the pop-up closes, as with Back. The notification is not
  dismissed on the phone and stays in *Notifications*. Calls, alarms and the
  actions menu are not affected.
- **Known limit in 1.0.0:** the wrist movement that lights the screen can also
  close the pop-up. If that happens, leave the option off.
- **Changed on `main` for 1.0.1, not released yet:** a movement that turns the
  screen on does not count. Once the screen is lit, two shakes within 1.5 seconds
  are needed. If the screen stays off (bright surroundings or motion backlight
  off), two shakes still close the pop-up, so there the wrist turn may still
  count. Not tried on a wrist.
- Shakes in the first 1.5 seconds after a notification shows are ignored, to
  limit accidental closing. *Settings > Buttons & Gestures >
  Shake sensitivity* changes how hard the shake must be.
- Walking, running or a gesture may close a pop-up by mistake. The notification
  is not lost; turn the option off if this happens.
- Usability check: tests and emulator, then a try on a Pebble Time 2, which
  found the limit above. How hard the shake must be is not confirmed.

## Gentle wake

- Where: *Alarms >* an alarm *> Gentle wake: Off*. Set per alarm,
  off by default.
- Steps: select the item to switch it on or off; keep Vibration on.
- What the wearer sees: at the alarm, the same vibration pattern starts at 25%
  strength and reaches full strength in 2 minutes. Sound is unchanged; low power
  mode skips the ramp.
- With Vibration off, *Gentle wake* is not listed (seen in the emulator). Its
  setting is kept and comes back with Vibration.
- Open points: the ramp itself was not tried, and the 2 minutes are not explained
  on the watch.

## Smart alarm fixes

- Where and steps: smart alarms work as before.
- What the wearer sees: with activity tracking off, the alarm rings at its set
  time and is shown as a basic one: titled "Alarm" in the timeline, without the
  smart icon in Alarms. Turn tracking on again and it is a smart alarm as before.
  *Switch to basic* stays in its menu. Both states of the list and the
  timeline were seen in the emulator.
- Open points: if tracking is switched while the watch is on the charger, the
  timeline may keep the old title until the alarms are next rebuilt.

## Skip the next alarm

- Where: *Alarms >* a repeating alarm that is on *> Skip Next*, after *Disable*
  and before *Delete*. It is not listed for *Just Once* alarms or alarms that
  are off.
- Steps: select *Skip Next*. There is no confirmation question.
- What the wearer sees: a green *Next skipped* message. The alarm stays on, the
  list shows *Next skipped* in place of its days, and the pin for that date
  leaves the timeline. Later pins stay.
- Undo: open the same alarm and select *Undo Skip*. This works until the skipped
  time passes. After that the alarm carries on by itself.
- The skip is also dropped if you change the time or days, turn the alarm off or
  delete it. Sound, vibration, *Gentle wake* and snooze settings stay as they are,
  and the skip is kept across a restart.
- Only one occurrence can be skipped at a time. An alarm that is ringing or
  snoozed is not affected: use its own buttons.
- A smart alarm is skipped completely, including its early wake window.
- Usability check: passed on the code and emulator captures; not tried on a
  watch.
- Open point: the Italian subtitle is now *Prossima saltata*; it was
  not checked on a screen.

## Watchface Saver

**Groundwork for developers: today it changes nothing you can see.** It works
only with watchfaces written to support it, and we know of none. No effect on a
watchface and no battery saving has been seen or measured.

- Where: *Settings > Display > Watchface Saver*. **On `main` the row is
  disabled** and reads *No compatible watchface*: selecting it opens nothing.
- In 1.0.0 it opens *Pause Animations* and *At Low Battery*, both **off by
  default**. On `main`, a choice left on is switched off when the watch starts,
  as long as no watchface supports the saver.
- When it is active: whenever *Pause Animations* is on; or, with *At Low
  Battery* on, at 20% or less while not charging.
- What a compatible watchface should do: stop its animations and update at most
  once a minute. The firmware never changes what a watchface draws.
- **For developers:** `watchface_saver_service_peek`,
  `watchface_saver_service_subscribe` and `watchface_saver_service_unsubscribe`
  (SDK revision 126).
- Usability check: the menu, its notices and the disabled row were seen in the
  emulator. The effect was not.

## Full caller name

- Where: incoming call screen. No setting.
- What the wearer sees: the full name when it fits (smaller font or two lines),
  otherwise first name and initials as before.
- Open points: visual check still to do.

## Launcher memory fix

- What the wearer sees: keeping the app list open while notifications arrive no
  longer runs it out of memory and restarts the watch. Nothing to enable.

## Next notification peek

From reading the code and from emulator captures (`4d0f7aadf`).

- Where: notification pop-ups and notification cards in Notifications (including
  groups), on rectangular screens such as Time 2. No setting. Round screens are
  unchanged.
- Steps: press Down, or swipe up, as usual.
- What the wearer sees: the banner of the next notification peeks in at the
  bottom with a down arrow. When the current one fits above that banner, one
  press of Down opens the next; a longer one, even if it would fit on the screen
  alone, needs a scroll first.
- Open points: not tried on a watch.

## Larger emoji

From emulator captures (`d81cb936f`).

- Where: notifications with *Settings > Display > Text Size > Larger*, while
  *Settings > Notifications > Text Size* is *Same as display* (the default). If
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

## Dictation lock

From reading the upstream change (PebbleOS PR 3529) and the usability review.

- Where: any dictation, for example a voice reply or *Reply with Voice*. No
  setting.
- Normal dictation: speaking ends it 2.5 seconds after the last word, instead
  of 2, or with Center (or tapping ✓).
- Pausing: while it says "Listening" ("In ascolto"), press Up or tap the
  padlock on the right side of the screen. A short vibration confirms the lock.
  The padlock leaves the action bar and the text reads "Listening 🔒" ("In
  ascolto 🔒"); silence no longer stops the recording.
- End: Center (or tapping ✓) ends it, Back cancels it, and without either it
  stops by itself after 15 seconds at most. The next dictation starts without
  the lock.
- Touch: while recording, only the two action bar icons react to touch. A tap
  that misses the padlock, or a tap anywhere else as before, does nothing.
- Limits: pressing Up again during the same dictation does nothing; there is no
  unlock before it ends. Nothing on screen counts down the 15 seconds.
- Open points: read from the upstream change and its tests. The unit tests
  pass, the voice integration test was not run; the Time 2 screens in Italian at
  normal and large text were not captured, and it was not tried on a wrist. On round
  watches the action bar touch zones now match the icons on every action bar,
  not only dictation; this was not tried on round hardware. Power impact was
  not measured: locking only extends a recording within the existing 15 second
  limit.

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

- Where: *Settings > Battery > Charge limit*.
- Steps: choose *No limit* (the default), *80%* or *90%*. A phone app may set
  any level from 50 to 95%, but no released app does yet.
- What the wearer should see: on the charger, charging stops at the chosen
  level and the watch runs from USB power. The charging screen goes away. On
  `main`, a screen then shows *Charging paused*, your limit in large digits, a
  battery bar filled to that level and *Limit reached*, for 3 seconds; a button
  closes it sooner. Small screens show *Charging paused: 80% limit* instead.
  After it, nothing on screen says that the limit is holding the charge.
  Charging resumes when the level drops below the limit.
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
  `CONFIG_EXPERIMENTAL_FEATURES`. *Settings > System > Developer > Calls >
  Hands-free Calls* is off at first: turn it on, or the app only asks to enable
  it.
- Steps: pick a favourite, which opens the confirmation directly, or choose
  *Dialpad*, type the number and choose *Review*. Then confirm with *Call*. Back
  or a right swipe goes back.
- What the wearer sees: the number to check before anything is dialled. The
  *Call* button appears after "Connecting..." ("No connection" if the phone does
  not answer), then the call screen shows "Dialing...".
- Open points: no call has been tried, on a phone or on a watch.

## Start-up logo

- Where: the white screen with the progress bar while the Pebble Time 2 starts.
  There is no setting.
- What the wearer sees: the VibbleOS mark in place of the usual logo, possibly
  only for a moment. The recovery firmware keeps the old logo.
- Open points: checked inside the built firmware file, never seen on a real
  start.

## More fixes

Nothing to enable. None of these was tried on a watch.

- **Dictation:** after you stop, the watch records for another 0.3 seconds, so
  that the last word is not cut. Never tried with a real microphone.
- **Messages from apps:** after a timeout and a failed send, an app can send
  again without being restarted.
- **Tall menu items:** a menu item taller than the screen is now drawn.
- **Minute history:** apps that ask from the middle of a minute now get data.
- **End of charge (on `main` for 1.0.1):** the screen no longer wakes when the
  charger reports the end of a charge and the cable state has not changed.
- **Battery:** the light sensor is no longer woken when the backlight cannot use
  it, and small incoming app messages no longer speed up Bluetooth. Both savings
  are estimates, not measured.
- **Heart rate and blood oxygen sensor:** measurements end on time, and the
  sensor recovers after an unexpected reset.
- **After a driver error:** backlight, compass, touch and light sensor no longer
  keep a wrong idea of their state.
- **Microphone (on `main` for 1.0.1):** after a recording error the watch now
  lets the microphone go and can sleep deeply again, instead of waiting for the
  app to close. Tested on a computer only.
- **Dictation and notifications (on `main` for 1.0.1):** if a notification
  covers the watch before the transcription arrives, the words already spoken
  are kept.
- **Time zone and hour changes (on `main` for 1.0.1):** the watchface shows the
  new time at once, not up to a minute later.
- **Sound, screen and hands-free (on `main` for 1.0.1):** some audio clocks are
  switched off after a sound or a recording; a slow screen update is no longer
  cancelled half-way; an error while saving phone contacts (experimental
  hands-free) no longer writes past its memory. No power was measured.
- **Bluetooth security (on `main` for 1.0.1):** nearby devices can no longer
  pair without a prompt, remove your phone's pairing or block Bluetooth by
  flooding it. See [Pairing again](#pairing-again).
- **Sleep and steps (on `main` for 1.0.1):** they are counted also while a
  watchface or app reads motion often, and a short delay no longer restarts the
  motion sensor.
- **Bluetooth:** if the phone does not grant the slow, power saving connection,
  the watch asks again later.
- **Battery safety:** the discharge current limit is written again after an
  interrupted write, and standby is decided on the up to date battery state.
- **Speaker:** a sound that starts at volume zero stays silent, and is heard
  from where it has got to if you raise the volume while it plays.
- **Buttons and backlight:** the light no longer turns off early with all four
  buttons and a finger held, and a button held during startup no longer sends a
  stray release.
- **Screen:** after a lost or failed frame it should no longer stay stuck or show
  old rows, and a rotation change during a frame should no longer mirror it.
- **Motor and motion sensors:** they recover better from a failed command or
  calibration.
- **Bluetooth power saving:** the fast mode after connecting and reconnecting
  lasts 10 seconds instead of 30. A refused power saving request is tried again,
  and another device failing to connect no longer restarts advertising. The
  saving was not measured.
- **For app developers:** vibration patterns can set the strength of each pulse
  (SDK revision 125). Never tried on a watch.
- **Drivers (on `main` for 1.0.1):** small fixes for rare error cases. Nothing
  to set and normally nothing looks different.

## Design corrections

From reading the code at `74160ee5c`, emulator captures and tests. Nothing was
tried on a watch, the layouts were checked in English only, and neither round
screens nor the JavaScript error were evaluated. There is nothing to enable.

- **App download errors:** two lines, cause then remedy, for example "No phone
  reply / Check phone" or "Transfer failed / Try again".
- **Health detail:** open the activity, sleep or heart rate detail. A missing
  figure reads "No data available" or "Tracking off". The summary card still
  shows a dash, and "Tracking off" on activity rarely appears.
- **Dark theme:** the factory reset confirmation, the notification group header
  and download errors are readable.
- **Shutdown and Auto-Lock:** small screens with large text ask "Shut down?";
  Time 2 keeps the full question. The setup hint reads "Add Lock now to Quick
  Actions" on `main` ("Quick Launch" in 1.0.0).
- **Weather:** swipe right to go back. On `main` the warning shown without a
  location also answers to touch.
- **Workout:** on a detected workout, the three dots on the Down side open the
  manual choice. Swipe right cancels the countdown. On `main` a right swipe
  also goes back on the Timer and Choose Workout screens.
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
- *Settings > System > Shut Down* and *Clear history* in Notifications: by
  touch, only a tap on the check icon on the right confirms. A tap elsewhere or
  a left swipe does nothing; a right swipe still cancels. Buttons work as
  before.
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

## Italian language

VibbleOS itself is in English. On the Pebble Time 2, Italian is built into the
firmware from 1.0.1 on: there is no language file to load, and new texts arrive
with each firmware update. It was tried only in the emulator, never on a watch.

- **Choose it:** on the watch, *Settings > Display > Language* and pick
  *Italiano*. *English* is always in the same menu to go back.
- **Coming from an older build:** if you already had the Italian pack, you stay
  in Italian after the update and the watch uses the built-in texts. *Italiano*
  is listed only once; the old `.pbl` file is ignored (you can leave it or
  remove it from the phone).
- **Other languages:** language packs installed from the phone still work.
  *Settings > Display > Language* lists them after *Italiano*; an installed
  Italian pack is not offered a second time.
- **Get the old pack (1.0.0 and earlier, or to build one):** the
  1.0.0 release has `VibbleOS-1.0.0-italiano.pbl`. To build it from the source,
  with GNU gettext installed:
  `tools/language_pack.py pebble/lang/it_IT/it_IT.po it_IT-VibbleOS.pbl`.
  Open it with the Pebble app, then choose it on the watch.
- What the wearer sees: the menus change language. Anything not translated
  stays in English.
- **Labelled `it_CH`:** both the built-in catalog and the pack carry this code
  instead of `it_IT` (*Settings > System > Information* shows its name,
  *Italiano*; 1.0.0 showed the code). This is on purpose: from a reading of the
  app's code, the phone app can replace a pack labelled `it_IT` with the
  published one, which lacks the VibbleOS texts. A watchface that looks only
  for `it_IT` may not recognize the watch as Italian.
- New screens on `main` are translated too: *Stanotte* (Last night), *Misura
  battito* (Measure HR), *Misura ossigeno* (Measure oxygen) and *Carica in
  pausa* (Charging paused). Several Settings and Health texts are shorter than
  before.
- Open points: at `9b36e30e6` an emulator walk of the Settings menus, their
  notices and the built-in apps at the largest text size found no cut text;
  longer notices scroll. Screens it does not reach were not checked. Long
  entries scroll when selected. Many names changed after that walk, so it says
  nothing about the new ones. None of this was checked on a watch.

The built-in catalog and the pack start from the community translation in
[pebbleos-translations](https://github.com/coredevices/pebbleos-translations)
(Apache-2.0), with the VibbleOS texts on top.

## Version number and updates

- Where: the *Firmware* line in *Settings > System > Information* reads the
  version in full, `1.0.0` on a release build tagged for that number, or the
  full `1.0.0-186-g19794f0` on a build after it. The *Package* line below shows
  the package label (for example `prova29` on a trial package, or `dev` on a
  build from `main` or a release), read from `VIBBLE_PACKAGE` at build time.
  The *Experimental* line says whether the experimental options are on in this
  build.
- [VibbleOS 1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0) was released on
  24 December 2026, as an experimental pre-release.
- **Updates are manual.** The watch does not update itself from VibbleOS: you
  download the `.pbz` file and open it with the Pebble app. See
  [Releases and updates](releases.md).
