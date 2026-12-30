# Changelog

Changes VibbleOS adds on top of PebbleOS, newest first. Authors and test status
of each are in [the feature list](docs/vibbleos/features.md).

## 1.0.1 (not released yet)

On `main`, without a tag or release. Unless an entry says so, nothing in this
section was checked on a watch.

### Added

- Italian built into the Time 2 firmware: *Italiano* is in *Settings > Display >
  Language* without loading a `.pbl` file, and new texts arrive with each
  update. Watches that already had the Italian pack stay in Italian after the
  update and see a single *Italiano* entry; the old file is left in place but
  no longer used. Other boards keep English only, and other language packs
  installed from the phone still work. Covered by unit tests and the emulator,
  not tried on a watch.
- Eight more workout types (PebbleOS #3516): *Cycling*, *Strength*, *Swimming*,
  *Skiing*, *Pickleball*, *Tennis*, *Boxing* and *Rowing* (*Ciclismo*, *Forza*,
  *Nuoto*, *Sci*, *Pickleball*, *Tennis*, *Boxe*, *Canottaggio*), started by hand.
  Swimming counts arm strokes instead of steps and ignores touches while active;
  the picker opens on the last workout used, lists recently started ones first and
  marks the position with a short bar instead of a dot per type; the activity
  card in Health gets a *TODAY'S WORKOUTS* page with the latest finished ones,
  only when there is at least one. Older firmware
  reads saved sessions of the new types as a generic workout; the original type
  is kept beside them. The official phone app doesn't know the new types and
  skips their activity records; the watch screens and insights show them. Not
  tried in the emulator or on a watch.
- Hold a finger on the watchface to open the app menu, **on by default**, on
  touch watches. The action can be changed or turned off in *Settings > Quick
  Actions*.
- Blood oxygen detail screen in the Health app: today's readings as a chart (up
  to 384 a day), with their range and number. Tap the card or press Select.
  Readings saved today by an earlier build of `main` carry over.
- *Measure oxygen* in the blood oxygen detail of the Health app: one reading
  on request, at most two minutes (a trial: on the one Time 2 tried, a
  successful reading came at 48 s). A filling bar shows how far the measurement
  has got and reaches full at its time limit (120 s). It needs oxygen on; the oxygen card is now listed also while
  it is off, and its button *Turn on oxygen* (*Attiva ossigeno*) turns the
  setting on. On the one Time 2 tried, a reading came out only on the fourth
  attempt; why the first three failed is not known.
- Blood oxygen: at the end of an on-demand measurement, a reading the sensor is
  not sure about shows *Uncertain reading* (*Lettura incerta*) with the value and
  *Keep still and try again.*, with a warning icon instead of *Reading
  complete*. No warning appears while the measurement is still running; it
  goes on until it gets a confident reading or reaches its time limit, and the
  reading still enters the card and today's chart as before. Not tried on a
  watch.
- For wrist tests, the watch log now records what each blood oxygen session
  produced, including the last value and the signal of each light
  ([diary](docs/vibbleos/guide.md#diary-in-the-watch-log)). The watch sends
  nothing new on its own.
- The daily diary line also counts how long the backlight was lit, how long the
  accelerometer was active and how many times the CPU left idle, without new
  wake-ups or sensors. `tools/night_report.py` prints them when present.
- For performance work: `CONFIG_VIBBLE_PERF`, **off by default**, logs each
  start phase once after the first frame, and CPU active time, idle residency,
  wake-ups and component on-time (screen light, heart sensor, accelerometer,
  speaker, vibration, estimated touch) on demand with the `perf` shell command
  in a developer build and once an hour from the analytics heartbeat. Cycles
  are estimated from active time at the logged CPU clock, not counted.
  `tools/perf_report.py` reads a watch log, bug-report zip or emulator log and
  adds flash/RAM from a build log or ELF; a first emulator baseline is in
  [firmware timing](docs/vibbleos/performance.md#measure-again). In no release,
  on in the trial packages from `prova32`. Not tried on a watch.
- *Measure HR* in the heart rate detail of the Health app: one reading on
  request, at most 45 seconds.
- *Last night*, the first page of the sleep detail: time slept, from when to
  when, and the battery level at the start and end. *No data* where missing.
- `tools/check_doc_names.py`: lists the screen names quoted in the VibbleOS
  documents that the firmware sources no longer have, in English and Italian.
- `tools/night_report.py`: a short report in Italian from the diary in the watch
  log, run on a computer.
- For developers: the Time 2 `pvt2` revision from PebbleOS (builds only, not in
  VibbleOS releases; do not install it on a `pvt` watch), and a build option with
  an emulator test that finds texts that do not fit.
- More [experimental power options](docs/vibbleos/battery.md#experimental-power-options):
  fewer periodic checks and larger motion batches, among others. **Off by
  default**, in no release, on in the `prova27` to `prova29` trial packages;
  no saving measured.
- A [shared minute wake-up](docs/vibbleos/battery.md#shared-minute-wake-up) for
  developers: one timer instead of separate ones for the clock check, activity,
  battery, dark mode and watchface minute ticks. **Off by default**, in no
  release, on in the `prova27` to `prova29` trial packages; no saving measured.
- Sleep: with heart rate monitoring on, a good timed reading also proves that the
  watch is worn, so a very still night is less likely to be discarded. Tried only in a
  computer simulation ([sleep tracking](docs/vibbleos/sleep.md#heart-sensor-at-night)).
- Experimental, **off by default**, in no release, on in the `prova27` to
  `prova29` trial packages: short daytime
  naps (`CONFIG_VIBBLE_NAP_HEART_RATE`, needs `CONFIG_EXPERIMENTAL_FEATURES`).
  A daytime sleep of about 20 minutes or more can be kept when every sleep
  minute is between 12:00 and 21:00 and at least one has a heart-rate reading
  showing the watch is worn and at least 5 beats below the resting heart rate.
  It reuses the existing readings and worn check; with heart-rate monitoring
  off no short nap is recorded and no extra sensor is turned on. It changes
  what Health and the timeline show. Not tried on a watch.
- Sleep: when a still night could also be a watch left on a table, the watch
  takes one heart rate reading to check that it is worn, also during *Still
  mode*, unless *Heart rate checks* is set to *Never*. Sleep accuracy and
  battery use are not measured; not tried on a wrist.
- A diary in the watch log for wrist tests: how the sleep check went, why a long
  sleep period was thrown away and, once a day, heart sensor time and battery
  used. No heart rate values and nothing new sent
  ([diary](docs/vibbleos/guide.md#diary-in-the-watch-log)).
- A one-page [watch check](docs/vibbleos/watch-check.md) for trying a build on a
  wrist, and a [recipe](.agents/skills/add-feature/SKILL.md) that AI agents
  follow when asked for a new feature.
- Watchface notification strip (PebbleOS #3505): *Settings > Notifications >
  Watchface Strip* (*Striscia sul quadrante*), **off by default**. While the
  watchface is showing, a notification slides up as a strip at the bottom with
  the app colour and icon, sender and first line; Up, Down, Select or a tap
  opens the full message, Back or a right swipe hides it, and it otherwise
  hides after *Notification duration* (or stays with *Until closed* / *Fino a
  chiusura*). New notifications
  replace it; apps still show notifications full screen. When it is switched
  on, a notice says: *Notifications slide up on the watch face. Tap to open,
  Back to hide.* Not tried in the emulator or on a watch.
- Dictation lock (PebbleOS #3529): dictation waits 2.5 seconds of silence
  instead of 2, and can record through a longer pause. While it says
  *Listening* (*In ascolto*), press Up or tap the padlock to lock it: the text
  reads *Listening 🔒* (*In ascolto 🔒*) and a short vibration confirms it.
  Center or ✓ ends the recording, Back cancels it, and it stops by itself after
  15 seconds at most; the next dictation starts unlocked. Only the two action
  bar icons react to touch while recording. Not tried on a watch; the Italian
  Time 2 screens were not captured.

### Changed

- Bluetooth: while waiting for the controller to confirm a packet sent over the mailbox,
  the CPU now rests in light sleep (WFI) between the 1 ms mailbox checks instead of
  spinning at full speed. Deep WFI and deep sleep stay blocked as before, and the
  1 s timeout is unchanged. No visible change. Covered by unit tests; saving not
  measured, not tried on a watch.
- Performance measurements: the opt-in snapshot (`CONFIG_VIBBLE_PERF`) now also
  logs the eight exceptions that woke the CPU most often since boot, one count
  per idle entry, so a watch log shows which interrupt is waking it. No effect
  on normal builds, which compile it out. Covered by unit tests.
- Start-up splash: the animation waits for its next frame with one timer, cut
  short when the watch is ready, instead of checking the stop flag every 10 ms.
  Nothing changes on screen. In the emulator (one run before and one after),
  first frame 21 ms sooner, 44 fewer wake-ups and 66 ms less CPU active in the
  first 10 s; steady rest unchanged. Not tried on a watch.
- Motion light (*Wake on motion* / *Luce al movimento*) is now its own row in
  *Display*, visible with every preset and on by default in all of them. It
  does not light the screen while asleep, and a night window from 22:00 to
  07:00 is on by default, with *Night off* and *Night hours* to change or disable
  it. All three presets, including *Max Brightness*, now adjust brightness to
  room light. With the experimental options only a turn of the wrist lights the
  screen, not a shake. Not tried on a watch yet.
- Experimental wrist-tilt light: the accelerometer and gyroscope are powered
  down while the sensor's wrist-tilt program is loaded or enabled, as ST
  requires, and its interrupt stays latched until read, so a busy handler does
  not miss the gesture. Not tried on a watch yet.
- Hold on the watchface: while the finger rests, a small ring near the bottom
  edge fills smoothly over the 0.8 seconds; lifting or moving early hides it.
  The menu or action then opens as before. Seen in the emulator only, not tried
  on a watch.
- Settings reorganised: *Buttons & Gestures* and *Battery* are new menus,
  *Quick Actions* is on the first page, everyday entries come first, and the
  1.0.0 *Themes* entry moved into *Display*. Several entries were renamed, in
  English and in the Italian pack
  ([what moved](docs/vibbleos/guide.md#menus-in-101)).
- Menu shortcuts and memory: *Quick Actions* sits on the first *Settings* page
  after *Buttons & Gestures* and leaves *Buttons & Gestures*. Gestures with an
  action are listed first; choosing one opens its action or app list directly,
  titled with the gesture, with a last row to switch lists (*Choose an app…* /
  *Choose an action…*). *Settings* reopens on the last top-level entry used;
  the app list keeps its place for 60 seconds (then starts from the top again,
  and a restart starts at the top) and follows Music or Workout if they move
  to the top while in use. Covered by unit tests and emulator captures, not
  tried on a watch.
- Settings that need another setting first stay listed and say why.
- Clearer texts: *Still mode* (*Stand-By Mode* in 1.0.0) says that it pauses
  heart rate and oxygen, except the sleep heart-rate check; a notice says when
  the charge limit pauses charging; *Active heart rate* off says that heart
  rate is hidden, also once in *Workout*; the sunset notice gives the
  6:00–18:00 default; the last *Quick Launch* texts say *Quick Actions*.
- *Watchface Saver* is disabled, with the reason, until a watchface supports it.
  A choice left on from 1.0.0 is switched off at start-up.
- The *Still mode* and sunset notices stay until you close them, and a tap on
  the text of a notice with a check now does what the check does.
- A new *Charging paused* screen shows your charge limit for 3 seconds. Charging
  itself is unchanged.
- The Health app no longer keeps the heart sensor on while it is open. Readings
  taken by hand, for a workout or by another app still enter the day's heart
  rate chart and zones, but no longer count for sleep.
- Shorter Italian texts, so that they fit at the largest text size.
- Clearer names in English and Italian: *Oxygen* / *Ossigeno* instead of SpO2,
  *Battito* instead of FC, *Sì/No* in switches, *Quadranti*, *Linea tempo*,
  *Elenco app* and one name, *Non disturbare*. Notification actions now say
  when they act on the phone (*Dismiss on phone* / *Togli dal telefono*,
  *Dismiss all* / *Togli tutte*), and the other menu texts follow the review
  (for example *Avvisi*, *Fino a chiusura*, *Rileva sonno*, *Blocco tasti*).
- More texts follow the review: the remaining *Sì/No* states (alarm vibration
  and the quick toggle results), *Serial number* under
  *System > Information*, the *Unlock: hold 2 s* subtitle under *Button lock*,
  *Pick area* and *Pick city* for the manual time zone, and *Background app*,
  *None (stop)* and its confirmation under *Developer*. The Auto-Lock setup
  notice now names the *Lock now* action. In Quick Actions the *Touch on/off*,
  *Airplane mode on/off*, *Backlight on/off* and *Auto-lock on/off* names
  match the others, and in Italian they read *Tocco sì/no*, *Modalità aereo
  sì/no*, *Retroill. sì/no* and *Blocco auto sì/no*; *Disable* is *Disattiva*,
  the dark-mode schedule is *Time range* / *Fascia oraria*, and the directions
  read *Premi Su*, *Premi Giù*, *Tieni Su*, *Tieni Centro*, *Tieni Giù* and
  *Tieni Indietro*.
  Under *System > Information* the *Firmware* line shows the whole version,
  without cutting the last character, and a new *Package* line names the trial
  package (for example *prova24*).
- With Health off, the Health and Workout apps say where to turn it on
  (*Settings > Health > Health tracking*); the Health settings rows say *Needs
  health tracking* and tapping one explains which row to turn on first.

### Fixed

- Menu labels fit again, including at the largest text size: in Italian the
  Quick Actions directions read *Premi Su*, *Premi Giù*, *Tieni Su*,
  *Tieni Centro*, *Tieni Giù* and *Tieni Indietro*; the Button lock combo
  title and row read *Combinazione* and its hint *Prima lo sblocco*; the touch
  row is *Touch* (*Tocco*) again; the auto-lock durations read *30 secondi* and
  *5 minuti*. The duplicate *Nessuna azione* (*Nothing*) action is gone from
  the Quick Actions list, and an old binding to it counts as *No action*.
  Choosing an *Auto-lock* duration resumes it when it was paused from Quick
  Actions. Covered by unit tests and emulator captures, not tried on a watch.
- Holding Select to dismiss all notifications now takes the advertised two
  seconds. A failed iPhone mute save leaves the alert in place and shows
  *Failed*. The watchface strip no longer repeats a lone title as its preview.

- The daily step alert waits while you walk and arrives after five consecutive
  minutes below 40 steps per minute. The Timeline entry keeps its usual time.
- Blood oxygen: saving a reading or opening the oxygen detail no longer restarts
  the watch. The 384-reading history record now stays off the small task stacks;
  the fault was only in the prova33 trial build. Covered by unit tests and a
  stack-frame check, not tried on a watch.
- Accelerometer FIFO (experimental power options): the driver drains it on the first
  watchdog pass that sees the interrupt line high, instead of waiting for twice the batch
  period, which at 26 Hz matches a full 512-word FIFO and lost up to about four seconds of
  motion samples per stall. Not tried on a watch.
- Watchface hold hint: pressing a button after the hold ring finishes no longer logs
  `Animation N does not exist`; the hint keeps its animation until it frees it once. No
  visible change. Covered by the build and unit tests, not tried on a watch.
- *Settings > Vibration*: scrolling onto *Hourly Notice* while its vibration is off (the
  default) no longer logs `Null VibeScore!`. No visible change. Covered by the build and
  unit tests, not tried on a watch.
- Blood oxygen and heart rate: an automatic oxygen window that ends while walking
  or while a live heart-rate reader is active no longer counts as a failed window
  and no longer stretches the next check; a heart-rate check due when an oxygen
  window ends starts at once instead of waiting for the next minute. Covered by
  unit tests, not tried on a watch.
- Blood oxygen: the filling bar of an on-demand reading reaches full at two
  minutes (120 s), the same limit the activity service uses; the 125 s timer is
  only the safety backstop. Covered by unit tests, not tried on a watch.
- English first-use notice for calendar events says *Calendar events* instead of
  the old name; the Italian *Default* style of the notification status bar
  reads *Predefinito*; the Italian name and title of the Call app read *Chiamate*
  instead of *Chiama* (the confirm button keeps *Chiama*).
- Vibration: the watch reuses the battery voltage measurement for five minutes
  across consecutive vibrations instead of measuring it again for each one. No
  time or battery saving was measured.
- Blood oxygen and heart rate: a second oxygen measurement started right after
  another is now kept as its own reading instead of overwriting it; a live heart
  rate request ends an automatic oxygen window at once instead of waiting for
  the next minute; the Health app refreshes the oxygen card after its detail
  screen; the heart
  rate light-control calibration labels queued frames with the gain they were
  sampled with after a second-photodiode change; and a failed PPG interrupt
  acknowledgement or wakeup no longer leaves the PPG interrupt line low or the
  chip awake. Covered by unit tests, not tried on a watch.
- With the experimental power options, Still mode counts the check interval
  that actually elapsed when the battery state changes it, and Wake on motion
  still uses shakes on watches whose accelerometer has no wrist tilt event.
- *System > Information > Legal* shows `repebble.com/terms` again instead of a
  hint to open the phone, which did nothing when selected.
- *Settings > Bluetooth*: the *Airplane mode* row says only *On* / *Off*
  (*Sì* / *No*) instead of the watch's own Bluetooth name.
- *Settings > Quiet Time > Silence now* shows the state of *Non disturbare* in
  effect, including a schedule or a calendar event, and flips that state like
  the Quick Action. Schedules and calendar events work as before; switching it
  off during a scheduled period overrides the schedule until its next boundary
  or a settings change, and during a calendar event overrides only that event,
  so the next event activates DND again.
- Workout: at the end of a workout without steps (*Cycling*, *Strength*,
  *Skiing*, *Pickleball*, *Tennis*, *Boxing*, *Rowing*), the average heart rate
  in the bottom heart band is no longer repeated in the pair above.
- Health: with oxygen off, the oxygen detail shows a dash and *Oxygen off*
  like the card instead of the last reading, its time or *No readings today*.
- Emulator: the Basalt build no longer restarts in a loop at startup for lack
  of memory; the unused radio buffers of the Cortex-M4 emulator now go to the
  system. Nothing changes on a watch.
- Hold on the watchface: an accidental touch on the dark, idle watchface no
  longer opens the chosen action or shows the ring; the hold starts only once
  the screen is awake (button, wrist movement or touch wake). Not tried on a
  watch.
- Workout: while paused, resting a finger on an action-bar icon (for example
  the stop icon) no longer arms the hold that resumes the workout, and lifting
  the finger after holding it does not trigger the icon.
- Health: the *Last night* page reads the night's battery levels once per night
  instead of on every redraw, and oxygen updates no longer reload a week of
  health data on every sample. No change on screen.
- Airplane mode Quick Action now sets the state asked in its prompt instead of
  toggling the current state.
- Health detail cards: touch scrolling and the action button respond again;
  tapping elsewhere on the page no longer turns oxygen on or starts a
  measurement. The page dots sit over the content but no longer intercept its
  touches.
- Touch: launching an app while still holding the watchface, for example with
  *Long touch*, no longer leaves a stale backlight hold; a contact reset now
  ends with a release. Workout and Health touch handlers use the last tracked
  finger position on release, so a release reported at (0, 0) no longer turns a
  tap into a swipe.
- Workout: pressing a button while a finger rests on the screen cancels the
  touch hold, so it cannot pause or resume the workout again after the button.
- *Measure HR* ignores an old cached reading and waits for a sample taken after
  the measurement started.
- Health: a daytime nap no longer takes over the night's battery record, so
  *Last night* keeps showing the Start and End battery levels.
- Motion light: with *Backlight* off the row still shows the choice and adds
  the reason, *On · light off* (*Sì · luce spenta*) or *Off* (*No*), like the
  Quick Action; turning motion light off does not move the preset to
  *Advanced*, and choosing a preset no longer turns motion light back on; the
  time summary reads 22-07 and fits with minutes (*On · no 22:30-07:00*). The
  Quick Action now has the same name (*Wake on motion* / *Luce al movimento*),
  asks before switching, says why the light is blocked, and adapts long
  messages to fit the result dialog. With the experimental options *Shake
  sensitivity* keeps its value and adds the note *not for the light* (*non per
  la luce*), for example *Medium-High · not for the light* (*Medio-alto · non
  per la luce*).
- Motion light: while the light cannot turn on (*Backlight* off, night hours,
  sleep, Quiet Time unless allowed), the watch unsubscribes the motion sensor
  and checks again on setting changes and every minute for the night hours and
  sleep state. Shake gestures and step counting are unchanged. Covered by unit
  tests, not tried on a watch.
- Sleep totals no longer include daytime naps: the day's sleep number and deep sleep now match
  the day bar and *Last night*, which already left naps out. Nap sessions are still kept.
- Hold on the watchface: the progress ring sits above the notification strip when one is
  showing, instead of covering its text.
- *Quiet Time > Notifications* (*Non disturbare > Notifiche*) labels say who closes the
  notification: *Off* (*No*), *On · Closes by itself* (*Sì · Si chiude da sola*) and
  *On · You close it* (*Sì · Chiudi tu*). The row is now named like the Notifications menu.
- Turning oxygen on shows a short notice: a reading can take up to 2 minutes, and after an
  empty check the next one waits longer.
- *Settings > System > Information* has an *Experimental* (*Sperimentali*) row saying whether
  the experimental options are on in this build.
- A cancelled display transfer clears any pending end-of-frame signal, so the next screen
  update cannot mistake it for its own.
- Fewer exchanges with the touch panel and the backlight chip for each touch and
  each light change, and lighter arithmetic for each motion sample. No change in
  what you see; not tried on a watch, and the time saved is not measured.
- Blood oxygen timed readings gave up after 45 seconds, often before the
  sensor had its first usable value: a timed reading now waits up to two
  minutes. After readings that find nothing the watch tries less often (up to
  four times the chosen interval, at most an hour), and a timed reading stops
  if you walk or an app asks for live heart rate. The sensor's light current is
  also reported correctly to the algorithm after an adjustment. Covered by unit
  tests, not tried on a watch.
- Screen transitions of the watchface, Health and actions no longer skip the
  frames that come while the display is still busy. Covered by a unit test, not
  tried on a watch.
- Less processor work at startup, while checking the system resources, and for
  each screen update. No change in what you see; the time saved is not measured.
- Menu scrolling: a quick flick no longer shoots far past the finger. The
  finger's speed is now measured over several touch samples (up to 100 ms)
  instead of the last two, a burst of events delivered late no longer counts
  as a huge flick, and the fastest coast was halved (maximum 1800 px/s for
  180 ms instead of 3600 px/s for 240 ms). Seen in the emulator, not tried on a
  watch.
- Workout: a right swipe now repeats Back on the Timer (active workout) and
  Choose Workout screens, instead of changing page or activity; a left swipe
  still goes to the next metric or activity. On the Weather warning shown when
  there is no location, tapping the check and swiping right now work. Seen in
  the emulator only, not tried on a watch.
- Drivers: 24 small fixes from a first pass over the Time 2 drivers, mostly
  rare error cases in the light, audio, watchdog, vibration, sensors, keys,
  touch, memory and pins. Normally nothing looks different. A build with them
  started on one Time 2 and about ten minutes of its log showed no errors;
  the fixes themselves were not tried.
- Drivers, second pass, 18 fixes: fewer interrupts when sending on the serial
  port, sleeping instead of spinning while the screen powers up, one clock
  switch per checksum, random numbers read safely from several places, bounds
  on flash erase and on the clock chip retry, and other error cases. In the
  experimental hands-free build, valid call audio is no longer rejected. The
  charger also rejects an impossible temperature reading. No
  saving was measured and none of it was tried on a watch.
- Health minute history, as apps read it, no longer returns minutes past the
  requested end when the first records are missing.
- Automatic blood oxygen measurements: a flat wrist resting on a desk is no
  longer skipped when the latest heart rate reading says the watch is on the
  wrist. Not tried on a watch.
- Less wasted work: the watch no longer writes the same time zone or battery
  record to flash again, the Health app reads only today's data for distance
  and calories at each step, and the hidden heart rate card and the blood
  oxygen measuring screen redraw less. No time or power saving was measured
  on a watch.
- Less wasted work, second round: the pulsing heart in the Health app stops
  while its card is hidden and draws half as many frames at the same speed,
  the sleep file stays open instead of being read again every 15 minutes, and
  the activity file is not opened when nothing changed. Calculated from the
  code, not measured on a watch.
- On round watches, an action bar tap now matches the icon above it on every
  action bar, instead of using three equal zones that could press the wrong
  icon (PebbleOS #3529). Not tried on round hardware.
- An action bar icon no longer looks stuck as pressed when the bar is removed
  and added again while a button is held (PebbleOS #3529).
- An experimental power option switched off the 3.3 V supply of the Time 2 and
  left the screen black. It is removed; normal packages never had it on. What to
  do, and which file to install, is in
  [If the screen stays black](docs/vibbleos/black-screen.md).
- Shake to close: the wrist movement that lights the screen no longer counts
  towards closing a notification.
- Blood oxygen: the last reading is no longer lost on a restart, and a reading
  from before midnight says it is from yesterday.
- At the end of a charge the watch no longer wakes its screen when the charger
  connection has not changed.
- After a microphone recording error the watch releases it and can sleep deeply
  again.
- Bluetooth: an error sending to the radio controller now releases the sleep
  block at once and is reported to the sender, instead of leaving it blocked for
  up to a second (upstream issue 3525).
- The watch no longer wakes the processor to re-check a heart sensor that cannot
  turn on, such as during *Still mode* or while charging. The saving has not
  been measured (upstream issue 2188).
- The Health notice about Insights is now translated.
- A nearby device can no longer remove the pairing with your phone while the
  watch is not open to pairing (upstream fix). If the phone has forgotten the
  watch, forget the phone on the watch too before pairing again.
- A nearby device that floods Bluetooth no longer blocks it until a restart
  (upstream fix).
- A nearby device can no longer pair with the watch without a prompt on its
  screen, and other Bluetooth security fixes from NimBLE 1.11.0 are in (upstream
  fix). Not tried on a watch.
- Dictation: when a notification covers the watch before the transcription
  arrives, the words already spoken are no longer lost (PebbleOS #3509).
- The watchface no longer shows the old time for up to a minute after a time
  zone change or a clock change of whole hours (PebbleOS #3507).
- The *Measure HR* error fits on the screen at the largest text size.
- In dark mode, dialogs, progress windows, notification dismissal and their
  transitions are black instead of gray; vector icons and the charging and first
  low battery pop-ups follow the theme too (PebbleOS #3513).
- Calls can light the screen separately from notifications: *Settings >
  Notifications > Call Backlight* (*Luce chiamate*), right below *Notification
  Light*. It is On by default because calls already light the screen. If you had
  turned *Notification Light* off, calls light the screen again: turn *Call
  Backlight* off too. The phone app does not have this control yet (PebbleOS
  #3511).
- Backlight colour on the watch: *Settings > Display > Backlight Color*
  (*Colore luce*) offers 12 colours, *Use night colour* (*Usa colore notte*) with
  a night colour and night hours, on watches with a colour backlight such as
  Time 2. Existing colours and hours stay as they are; a colour set from the
  phone outside the 12 shows as *Custom*. *Use night colour* turns on only after
  a night colour different from the day colour is chosen, and turns off if the
  two become equal (PebbleOS #3519).
- The night backlight colour can fade instead of switching abruptly: *Settings
  > Display > Backlight Color > Colour change* (*Colore luce > Passaggio colore*)
  offers *Instant* (*Istantanea*, default, as before), *Gradual* (*Graduale*,
  over the hour around each night-hours boundary) and *Sun Position*
  (*Posizione del sole*, following the sun from the phone's current weather
  location). Without a location, *Sun Position* falls back to the gradual
  blend around *Night start-end* and shows *Needs location* (*Serve posizione*).
  The row appears only with *Use night colour* on; with the light off or *Use
  night colour* off there is no new timer or wake. A continuously lit screen
  re-checks once a minute and rewrites the LED only when the colour changes.
  Power was not measured; the circadian mode (PebbleOS #3521) is not included
  (PebbleOS #3520).
- Some internal audio clocks stayed on after a sound or a recording; they are
  now switched off with it. Switching off the whole audio block is only in the
  experimental power option. Not tried on a watch, no power measured (upstream
  issue 3523).
- A screen update that was slow to start could be cancelled half-way; the time
  limit now counts from when it has started (upstream issue 3526).
- Experimental hands-free: an error while saving the phone's contacts no longer
  writes past the end of the memory set aside for them (upstream issue 3524).
- With an app that reads motion quickly, a short delay no longer restarts the
  motion sensor stream (112 restarts in one night on one watch). The fix itself
  was not tried on a watch.
- With a watchface or app that reads motion often, sleep and steps were not
  counted: the shared sensor buffer was too small for the batch that activity
  tracking waits for. The limit is also in PebbleOS. Not tried on a watch.
- That fix was not enough with a watchface that reads motion one sample at a
  time: tiny differences in timing filled the same buffer with bookkeeping, so
  sleep could still be missing. Covered by a unit test, not tried on a watch.

### Documentation

- A page on sleep tracking: how it works, its limits and how it compares with
  published methods ([sleep tracking](docs/vibbleos/sleep.md)). No code change.

## 1.0.0 (24 December 2026)

[Experimental pre-release](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0), tag
`v5.0.0-vibble1.0.0`. A build of the same code was tried on a Pebble Time 2 and
reported to work; features were not checked one by one on the watch.

Known limit: the wrist movement that lights the screen can also close a
notification when *Shake to Close* is on.

### Added

- Its own version number: a release shows *VibbleOS 1.0.0* in *Settings > System >
  Information*. Updating is manual, by opening the `.pbz` file with the Pebble
  app.
- Privacy Lock, off by default: no notification pop-ups while the watch is locked
  (upstream report 1429). It is not security; calls and alarms still show.
- Blood oxygen on the watch: the last reading on a Health app card of its own, shown while SpO2 is on.
  Measuring stays off by default, and no real reading has been seen yet.
- Shake to close, off by default: two wrist shakes close a notification pop-up.
- Watchface Saver settings and API (SDK revision 126), off by default. Groundwork
  for developers: no watchface is known to use it, and no saving was measured
  (upstream report 663).
- Skip only the next ring of a repeating alarm (upstream report 939).
- Optional Italian language pack, from the PebbleOS community translation
  (Apache-2.0) with the VibbleOS texts. It is labelled `it_CH`, so that the phone
  app does not replace it.
- VibbleOS mark while the Time 2 starts.
- Apps can set the strength of a vibration pattern (SDK revision 125,
  upstream PR 3497).
- Optional charge limit, off by default: *Settings > System > Charge Limit*,
  80% or 90% (upstream PR 1156). Not tried on a real charger.
- Sunset to sunrise dark mode (upstream PR 2923).
- Apps can set the microphone gain; higher default on Time 2
  (upstream PR 3484).
- Button lock with unlock combo, Quick Launch actions and auto-lock
  (upstream PR 1838).
- Blood oxygen readings for apps (upstream PR 2200).
- Bluetooth LE accessories for apps, off in the standard builds
  (upstream PR 3454).
- Gentle wake: an alarm option whose vibration grows gradually (upstream PR 3258).
- Down arrow on the next notification's banner, shown at once when the current
  notification fits (upstream PR 3194).
- 36 point emoji at the largest text size; emoji sequences are only partly
  supported (upstream PR 2505).
- Call app for hands-free dialing, not in the standard builds
  (upstream PR 3437).
- Rust driver classes for clocks, charger, flash, sensors, LEDs, haptics,
  backlight and more; the Rust code is not built yet (upstream PR 3464).
- RAM error correction on the PAC55xx development board (upstream PR 3334).

### Changed

- Small power savings, not measured: the fast Bluetooth windows after connecting
  and reconnecting last 10 seconds instead of 30, the activity service and the
  heart rate sensor skip writes that change nothing, and the periodic battery
  line is no longer kept in the log.
- **A workout started by hand records heart rate only with *HR During
  Activity* on, which is off by default** (upstream report 3444).
- Dictation records 0.3 s more after you stop, so the last word is not cut
  (upstream report 1423).
- Two small battery savings, not measured: the light sensor, and Bluetooth for
  small incoming app messages (part of upstream PR 2805).
- Clearer texts for existing features: the button lock message names touch and
  the unlock gesture; picking *Sunset to Sunrise* says where the times come from;
  *Gentle Wake* is listed only with vibration on; the Quiet Time row *Touch* is
  now *Light on touch* and the notification row *Status Bar* is *Clock & Music*;
  a smart alarm is shown as a basic one while activity tracking is off.
- App download errors say what happened and what to do, and Health details say
  why a figure is missing.
- Right swipe goes back in Weather; clearer detected workout and alarm deletion
  screens.
- Auto-dismiss of notifications in Quiet Time, off by default here (upstream PR 2989).
- Call audio route menu on touch watches; hands-free calls and iOS Call Back
  are off in the standard builds (upstream PR 3429).
- The music clock follows the notification status bar style (upstream PR 3193).
- In Quiet Time, touch keeps a lit backlight on (upstream PR 3316).
- The incoming call screen shows the caller's full name when it fits
  (upstream PR 3368).

### Fixed

- Apps can send messages again after a timeout and a failed send
  (upstream report 3446).
- Menu items taller than the screen are drawn (upstream report 2723).
- Minute history asked from the middle of a minute returns data
  (upstream report 2771).
- A flag emoji no longer leaves a piece of the next word, or a second flag, at
  a line end.
- Compass: the measurement is no longer read before it is ready.
- Heart rate and blood oxygen sensor: measurements end on time, and the sensor
  recovers after an unexpected reset.
- Backlight, compass, touch and light sensor: a driver error no longer leaves
  the watch with a wrong idea of their state.
- Bluetooth asks again later when the phone does not grant the slow, power
  saving connection.
- Battery: the discharge current limit is written again after an interrupted
  write, and standby is decided on the up to date battery state.
- Battery gauge timing keeps fractions of a second, and two usage statistics
  (Bluetooth intervals, once-a-second watchfaces) are counted correctly.
- Dark theme legibility of the factory reset, notification group header and
  download errors; shutdown and Auto-Lock texts that were cut off.
- 42 emoji that showed as boxes (upstream PR 3412).
- Last notification page with only the time on round screens
  (upstream PR 3486).
- Smart alarm scheduling and state transitions (upstream PR 3112).
- Restart when notifications arrive with the app list open (upstream PR 3488).
- Stray touches no longer shut down, clear the notification history, cancel an
  app download or answer or end a call.
- A sound started at volume zero stays off the speaker, and is heard if the
  volume is raised while it plays.
- Backlight no longer turns off early with all four buttons and a finger held,
  and a button held during startup no longer sends a stray release.
- Screen: a lost or failed frame no longer leaves it stuck or showing old rows,
  and a rotation change during a frame no longer mirrors it.
- Motor, compass, motion and heart rate sensor drivers recover from failed
  commands and calibrations.
- Bluetooth: a refused power saving request is tried again, a failed connection
  of another device no longer restarts advertising, and a lost confirmation
  from the radio no longer keeps the processor from resting.

### Internal and documentation

- Compass heading for apps in the emulator (upstream PR 3343).
- Script and check for the test resource snapshots (upstream PR 2555).
- Log raw values on a negative music position (upstream PR 2559).
- Music integration test waits for the position (upstream PR 2556).
- `pblprog-sifli` programmer documentation (upstream PR 3126).
- VibbleOS guides, contribution rules and pull request template.
- VibbleOS header and emulator screenshots in the README, and a security policy
  of its own.
- Guides to install on a Pebble Time 2, go back to the official firmware and
  use the new features.
- Guide to battery and power saving settings.
- One list of every feature with where it is, its default and how far it was
  tried.
- Graphic and interaction standard (`docs/vibbleos/design/`).
