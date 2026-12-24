# Features added on top of PebbleOS

Only changes that have landed on `main` are listed. Proposals are
written as "upstream PR 1234", on purpose without `#` or a link, so that nothing
here notifies the upstream repository.

Status levels are defined in [What VibbleOS is](index.md). How to use each
feature is in [Using the new features](guide.md).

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
| Clearer texts | The lock message names touch and the unlock gesture, two menu rows say what they change, Gentle Wake and Smart Alarm only show when they can work, and Sunset to Sunrise says where its times come from. English only | VibbleOS | VibbleOS | Unit tests; screens seen in the emulator (Emery); not tried on a watch |
| Charge limit | Optional (off by default): stops charging at 80% or 90% and runs from USB power; the phone may set 50 to 95% | upstream PR 1156, watch menu by VibbleOS | Shashvat Prabhu | Unit tests; menu seen in the emulator (Emery); **never tried on a real charger** |
| Flags at a line end | A flag emoji no longer leaves a piece of the next word, or a second flag, at a line end | VibbleOS | VibbleOS | Unit test and emulator (Emery); not tried on a watch |

### Under the hood

| Change | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Compass read timing | Waits for the measurement before reading it | upstream commit 70ad674c8 | Gerard Marull-Paretas | Builds; compass not tried on a watch |
| Gauge and statistics fixes | Battery gauge interval keeps fractions of a second; Bluetooth interval timers stop with the stack; once-a-second ticking is reported at each heartbeat | VibbleOS (upstream reports 3473, 3474, 3475) | VibbleOS | Unit tests |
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

## Adding an entry

Add one row per landed change, in the same pull request that lands it or right
after:

| Feature | What it does for the wearer | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| *Example only* | *One sentence* | *upstream PR 0000, or VibbleOS* | *Name* | *Builds* |

- State the highest status actually reached, and name the board or watch.
- Keep the original author's name as it appears in the Git commits, without
  email address.

## Describing how to use it

Every new feature gets a UX review before it lands: can the wearer find it and
use it, and how? Add a short entry to [Using the new features](guide.md):

> **Example only: feature name**
>
> - Where: *Settings > Menu > Option*, on by default or off.
> - Steps: the buttons or touches, in order.
> - What the wearer sees: the result, and how to turn it off.
> - Usability check: passed or open points, based on code, emulator or watch.

A review of the code or the emulator is not a test with a person on a real
watch: say which one was done.
