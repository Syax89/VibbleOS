# Features added on top of PebbleOS

Only changes that have landed on `main` are listed. Proposals are
written as "upstream PR 1234", on purpose without `#` or a link, so that nothing
here notifies the upstream repository.

Status levels are defined in {doc}`index`.

## Landed

**Code review:** the two blocks of imports and the changes made after them, up
to `c1a1bb315`, passed. The third block of imports passed, up to `4d0f7aadf`.

### For the wearer

| Feature | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Sunset to sunrise dark mode | Dark mode can follow sunset and sunrise, on watches with a color backlight | upstream PR 2923 | Will Garza | Unit tested |
| Missing emoji | Draws the 42 emoji that showed as boxes | upstream PR 3412 | Valentin Semirulnik | Unit tested |
| No lone timestamp on round cards | On round screens, a notification no longer adds a last page holding only the time | upstream PR 3486 | Joshua Jun | Unit tested (round only, not Time 2) |
| Microphone gain | Apps can set the microphone gain (SDK revision 124), and the Time 2 default rises to 36 dB | upstream PR 3484 | Joshua Jun | Unit tested; microphone not tried on a watch |
| Button lock | Locks buttons and touch, with an unlock combo (off by default), two Quick Launch actions (lock buttons, toggle auto-lock) and auto-lock | upstream PR 1838 | Andreas Unterkircher | Unit tested |
| Auto-dismiss in Quiet Time | Option to dismiss notifications arriving during Quiet Time; off by default on this fork | upstream PR 2989 | Eric Migicovsky | Unit tested |
| Music clock size | The music app clock follows the notification status bar style | upstream PR 3193 | Thomas Wayne McCarthy | Unit tested |
| Backlight and touch | In Quiet Time, touching keeps an already lit backlight on | upstream PR 3316 | Pal Marci | Unit tested |
| Call Audio | On touch watches, an audio route menu when the phone app reports a headset. Hands-free calls and iOS Call Back are **off in the standard builds** (they need `CONFIG_EXPERIMENTAL_FEATURES`) | upstream PR 3429 | Eric Migicovsky | Unit tested; hands-free is not in the standard firmware; no call tried |
| Blood oxygen for apps | Apps can read the latest SpO2 value (SDK revision 122) | upstream PR 2200 | Russell York | Unit tested |
| Gentle wake | Per-alarm option (off by default): the alarm vibration starts weak and grows to full strength | upstream PR 3258 | Oliver Bender | Unit tested; in the emulator only the "Gentle Wake: Off" menu entry was seen, so toggle and behavior are still to be tried before relying on it |
| Smart alarm fixes | A smart alarm with activity tracking off rings at its set time; reloading no longer repeats or skips an occurrence | upstream PR 3112 | Justin Sunseri | Unit tested; to be tried in the emulator before relying on it |
| Full caller name | The incoming call screen shows the whole name when it fits, instead of initials; names up to 63 bytes are kept | upstream PR 3368 | Will Garza | Unit tested; visual check still to do |
| Next notification peek | On rectangular screens, the next notification's banner shows a down arrow, and a notification that fits shows it at once, so one press of Down moves on | upstream PR 3194 | Thomas Wayne McCarthy | Emulator (Emery); not tried on a watch |
| Larger emoji | At the largest text size, many emoji are drawn at 36 pt like the text. **Partial support:** sequences and line ends have limits, see below | upstream PR 2505 | Scott Anderson | Emulator (Emery), with known limits; not tried on a watch |
| Call app | Dial a number or a favourite from the watch. **Not in the standard builds**: it needs the experimental hands-free calls | upstream PR 3437 | Eric Migicovsky | Unit tested in parts; no call tried |
| App download errors | A failed download says what happened and what to do, and a phone that does not reply has its own message. English only | VibbleOS | VibbleOS | Emulator and unit tests |
| Health detail without data | Says "No data available" or "Tracking off" where a figure is missing, and shows a real zero as zero. English only | VibbleOS | VibbleOS | Unit tested |
| Dark theme legibility | Readable factory reset confirmation, notification group header and download errors | VibbleOS | VibbleOS | Emulator |
| Texts no longer cut off | Shorter shutdown question on small screens with large text, and a shorter Auto-Lock setup hint. English only | VibbleOS | VibbleOS | Emulator and unit tests |
| Swipe right in Weather | Goes back from the forecast, the card and the clock | VibbleOS | VibbleOS | Emulator |
| Workout screens | A detected workout shows three dots on the Down side, and a swipe slides the countdown away | VibbleOS | VibbleOS | Emulator and unit tests |
| Alarm and audio animations | A shredder when dismissing also deletes the alarm; the Call Audio menu opens and closes with the usual animation | VibbleOS | VibbleOS | Emulator |
| Launcher memory fix | Keeping the app list open while notifications arrive no longer restarts the watch | upstream PR 3488 | Angel Lopez | Unit tested |
| Stray touch protection | An accidental tap or swipe no longer shuts down, clears the notification history, cancels an app download or answers or ends a call | VibbleOS | VibbleOS | Emulator (shutdown, clear history, app download, calls); not tried on a watch |

### Under the hood

| Change | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Backlight LED write | Skips writing the LED again when the color has not changed, to avoid needless work; no effect on use | VibbleOS | VibbleOS | Builds and targeted tests (3 of 3); power saving not measured |
| Bluetooth accessories for apps | Apps can connect to Bluetooth LE accessories such as heart rate straps (SDK revision 123). **Off in the standard builds**: no board sets `CONFIG_BT_CENTRAL` | upstream PR 3454 | Scott Harrison | Unit tested; not in the standard firmware (option off) |
| Compass in the emulator | Apps in `qemu_pebble` get the compass heading sent from the computer; no effect on a watch | upstream PR 3343 | Eric Migicovsky | Unit tested; not tried in the emulator here |
| Test resource snapshots | A script regenerates them, and the test workflow fails when they are out of date | upstream PR 2555 | Scott Anderson | Unit tests run with the new snapshots |
| Music position log | Logs the raw values when the track position comes out negative, to diagnose a rare fault | upstream PR 2559 | Scott Anderson | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Music integration test | The test waits for the reported position instead of reading it once | upstream PR 2556 | Scott Anderson | Integration test not run |
| Rust driver classes | Adds Rust access to clocks, charger, flash, sensors, LEDs, haptics, backlight and more | upstream PR 3464 | Gerard Marull-Paretas | C parts unit tested and built; Rust not built, still to be compiled |
| RAM error check on PAC55xx | Turns on RAM error correction on a development board; not a Pebble Time 2 change | upstream PR 3334 | Gerard Marull-Paretas | Not built for its board |
| Programmer documentation | Tells the two `pblprog-sifli` boards apart and adds photos | upstream PR 3126 | Eric Migicovsky | Documentation only, site not built |

Imports listed up to `d81cb936f`, plus two changes to earlier ones: auto-dismiss
in Quiet Time is off by default, and the gift box install screen (upstream PR 3036)
was imported and then reverted, so installing an app shows the progress bar as in
PebbleOS.

- First block (up to `dc4cf9d7e`): release build for `obelix@pvt` and unit
  tests, 677 of 677, passed.
- Second block (up to `9d3deeaab`): release build for `obelix@pvt` and unit
  tests, 682 of 682 with fuzz tests, passed.
- Later changes: release build for `obelix@pvt` passed; unit tests passed, 682
  of 682 with fuzz tests at `968b48d7b`, and 645 of 645 without them at
  `a97f28e41`, which adds the backlight LED change.
- Stray touch protection (`c1a1bb315`): release build for `obelix@pvt` passed;
  tests, 687 of 687, passed.
- Third block (up to `d81cb936f`): build for `obelix@pvt` passed; tests, 689 of
  689, passed. A later fix keeps the banner title clear of the new down arrow
  (`4d0f7aadf`); it was checked on emulator captures.
- Design corrections (`74160ee5c`): build for Pebble Time 2 passed; tests, 690 of
  690, passed.
- First run on a real watch: `v4.48.0-1593-g035f5c192` was installed on a
  Pebble Time 2 and reported to work without problems in a first use. Features
  were not checked one by one, so their status stays as listed. Calls, touch,
  battery over several days and going back to the official firmware are still
  to be checked.

## How to use new features

Every new feature gets a UX review before it lands: can the wearer find it and
use it, and how? Add a short entry here for each one:

> **Example only: feature name**
>
> - Where: *Settings > Menu > Option*, on by default or off.
> - Steps: the buttons or touches, in order.
> - What the wearer sees: the result, and how to turn it off.
> - Usability check: passed or open points, based on code, emulator or watch.

A review of the code or the emulator is not a test with a person on a real
watch: say which one was done.

The entries below come from reading the code at `968b48d7b`. None of these flows
was tried in the emulator or on a watch, except where an entry says so.

### Sunset to sunrise dark mode

- Where: *Settings > Themes > Dark Mode > Sunset to Sunrise*, on watches with a
  color backlight. Off by default.
- Steps: highlight the option and press Select, or tap it.
- What the wearer sees: dark theme after sunset, light after sunrise, using the
  times the phone sends. Choose *Off* in the same menu to stop.
- Open points: without those times from the phone the watch never darkens, and
  nothing says why.

### Missing emoji

- Where and steps: nothing to do; emoji in message text that showed as empty
  boxes now draw.
- Open points: rendering not checked on a screen.

### No lone timestamp on round cards

- Where: notification detail on round watches only (not Time 2). No setting.
- What the wearer sees: no extra last page holding only the time; in that case
  the card shows no timestamp at all.
- Open points: check on round hardware.

### Microphone gain

- Where: no menu on the watch. Apps that record can set the gain; the Time 2
  default rises from 30 to 36 dB. Microphone access is granted per app in the
  phone app.
- What the wearer sees: recordings may be louder or clearer. An app choosing a
  high gain can clip loud sounds; removing its microphone permission is the only
  way to stop it.

### Button lock

- Where: *Settings > Quick Launch >* a Hold row *> Actions > Lock Buttons* (not
  offered on Tap rows), and *Settings > System > Button Lock* for Hold Duration
  (default 2 s) and Lock Combo (Back + Down, Up + Center or Center + Down; off by
  default). Once an unlock gesture exists, Auto-Lock (off by default), Applies To
  and Not While Charging appear there too.
- Steps: hold the Quick Launch gesture on the watchface, or hold the Lock Combo
  anywhere. Unlock the same way.
- What the wearer sees: "Buttons Locked" with a vibration; buttons and touch stop
  working, and pressing a button shows how to unlock. A reboot unlocks. To turn
  it all off, set Lock Combo and Auto-Lock to Off and remove the Quick Launch
  binding. *Toggle Auto-Lock* in Quick Launch only pauses Auto-Lock.
- Open points: setup is split between two menus; the message does not mention
  touch, and tapping the locked screen shows no hint.

### Auto-dismiss in Quiet Time

- Where: *Settings > Quiet Time > Notifications*. Default on this fork:
  *On - Persistent* (no auto-dismiss).
- Steps: press Select to cycle *On - Persistent*, *On - Auto Dismiss*, *Off*.
- What the wearer sees: with *On - Auto Dismiss*, a notification leaves the screen
  after the usual timeout and stays in the history. *Off* hides notifications
  during Quiet Time.
- Open points: check the width and translation of the longest label.

### Music clock size

- Where: *Settings > Notifications > Status Bar* (the "Clock Style" menu), on
  rectangular watches.
- What the wearer sees: the Music app clock follows that style. Over album art it
  is outlined and at least "Big & Bold"; without art it may use a smaller size
  than chosen to clear the artist line. *Default* restores the usual clock.
- Open points: nothing says that this setting also changes Music.

### Backlight and touch

- Where: *Settings > Quiet Time > Backlight > Touch*; applies when it is Off.
- What the wearer sees: touch never lights a dark screen, but keeps an already
  lit one on until the usual delay after the finger lifts.
- Open points: the setting does not explain this, so it is hard to discover.

### Call Audio

- Where: on touch watches, during a call, only when the phone app reports audio
  routes such as a headset.
- Steps: tap the route button, or press Select on its action bar icon, then pick
  the phone or the headset. Back closes without changing.
- What the wearer sees: a "Call Audio" menu with the current route checked. The
  *Watch* route, hands-free answering and iOS Call Back are not in standard
  builds.
- Open points: depends on the phone app; no real call tried. For answering and
  ending calls by touch, see *Stray touch protection* below.

### Blood oxygen for apps

- No effect on use: apps can read the latest valid value.

### Gentle wake

- Where: *Alarms >* an alarm *> Gentle Wake*. Set per alarm, off by default.
- Steps: select the item to switch it on or off; keep Vibration on.
- What the wearer sees: at the alarm, the same vibration pattern starts at 25%
  strength and reaches full strength in 2 minutes. Sound is unchanged; low power
  mode skips the ramp.
- Open points: only the "Gentle Wake: Off" menu entry was seen in the emulator.
  The item is offered even with Vibration off, where it does nothing, and the
  2 minute ramp is not explained.

### Smart alarm fixes

- Where and steps: smart alarms work as before.
- What the wearer sees: with activity tracking off, the alarm rings at its set
  time.
- Open points: it still shows as a smart alarm in that case, with no explanation.
  To be tried in the emulator.

### Full caller name

- Where: incoming call screen. No setting.
- What the wearer sees: the full name when it fits (smaller font or two lines),
  otherwise first name and initials as before.
- Open points: visual check still to do.

### Launcher memory fix

- No effect on use.

### Next notification peek

From reading the code and from emulator captures (`4d0f7aadf`).

- Where: notification pop-ups and notification cards in Notifications (including
  groups), on rectangular screens such as Time 2. No setting. Round screens are
  unchanged.
- Steps: press Down, or swipe up, as usual.
- What the wearer sees: the banner of the next notification peeks in at the
  bottom with a down arrow. When the current one fits on the screen, it shows
  without scrolling, and one press of Down opens the next.
- Open points: not tried on a watch.

### Larger emoji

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
  - a keycap such as 1️⃣ shows as the digit 1;
  - a flag emoji near the end of a line can leave a piece of a word drawn twice.
    This also happens in PebbleOS without this change.

### Call app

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

### Design corrections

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
- **Known limits:** see {doc}`design/Review-notes`, which also covers Italian on
  small screens.

### Stray touch protection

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

## Adding an entry

Add one row per landed change, in the same pull request that lands it or right
after:

| Feature | What it does for the wearer | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| *Example only* | *One sentence* | *upstream PR 0000, or VibbleOS* | *Name* | *Builds* |

- State the highest status actually reached, and name the board or watch.
- Keep the original author's name as it appears in the Git commits, without
  email address.
