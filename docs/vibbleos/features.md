# Features added on top of PebbleOS

Only changes that have landed on `main` are listed. Proposals are
written as "upstream PR 1234", on purpose without `#` or a link, so that nothing
here notifies the upstream repository.

Status levels are defined in [What VibbleOS is](index.md). How to use each
feature is in [Using the new features](guide.md).

## Every feature at a glance

This is the one list of what VibbleOS adds. A linked name opens the page that
says how to use it.

- **Default:** *On* means it works without setting anything; *Off* means you turn
  it on; *Experimental* and *Not in the standard firmware* need a special build.
- **Tried:** *Tests* are automated tests on a computer, *Emulator* is the
  simulated watch. Code review is noted below the lists.
- **On a real watch,** no feature has been checked one by one. A general first
  use of `v4.48.0-1593-g035f5c192` on a Pebble Time 2 was reported to work; the
  clearer texts, the charge limit and the later fixes came after that build.

### Notifications and messages

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Auto-dismiss in Quiet Time](guide.md#auto-dismiss-in-quiet-time): notifications can leave the screen by themselves | *Settings > Quiet Time > Notifications* | Off | Tests | Longest menu label not checked for width |
| [Next notification peek](guide.md#next-notification-peek): a down arrow and a banner show the next one | Notification pop-ups and cards, rectangular screens | On | Emulator | Round screens unchanged |
| [Larger emoji](guide.md#larger-emoji): emoji as big as the text | *Settings > Display > Text Size > Larger* | Only with that text size | Emulator | Some flags and combined emoji draw wrongly |
| [Flags at a line end](guide.md#flags-at-a-line-end): no more repeated word piece or extra flag | Message text | On | Tests, emulator | Other flag limits remain |
| [Missing emoji](guide.md#missing-emoji): 42 emoji no longer show as boxes | Message text | On | Tests | Rendering not checked on a screen |
| [No lone timestamp](guide.md#no-lone-timestamp-on-round-cards) on a last page | Round watches only, not Time 2 | On | Tests | Not checked on round hardware |
| [Shake to close](guide.md#shake-to-close): shaking the wrist takes the notification off the screen | *Settings > Notifications > Shake to Close* | Off | Tests, emulator | Never tried on a wrist, where walking or gestures may close it |

### Calls

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Call Audio](guide.md#call-audio): pick the phone or a headset during a call | Call screen, touch watches | On; shown when the phone app reports a headset | Tests | No real call tried |
| [Full caller name](guide.md#full-caller-name) instead of initials | Incoming call screen | On | Tests | Not checked on a screen |
| [Call app](guide.md#call-app): dial a number or a favourite from the watch | *Call* in the app list | Experimental: not in the standard firmware | Tests in part | No call tried |
| [Hands-free calls and iOS Call Back](guide.md#call-app): call audio on the watch | *Settings > System > Debugging > Hands-free Calls* | Experimental: not in the standard firmware | Tests | No call tried |

### Alarms

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Gentle wake](guide.md#gentle-wake): the vibration grows gradually | *Alarms >* an alarm *> Gentle Wake* | Off, per alarm; hidden while Vibration is off | Tests; menu seen in the emulator | The 2 minute ramp itself not tried |
| [Smart alarm fixes](guide.md#smart-alarm-fixes): rings on time, and shows as a basic alarm without activity tracking | *Alarms* and the timeline | On | Tests; list and timeline seen in the emulator | Timeline may keep the old title for a while |

### Buttons and touch

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Button lock](guide.md#button-lock): locks buttons and touch, by hand or automatically | *Settings > System > Button Lock* and *Settings > Quick Launch* | Off | Tests; pop-ups seen in the emulator | Setup split between two menus; no hint when the locked screen is tapped |
| [Stray touch protection](guide.md#stray-touch-protection): no accidental shut down, clear or call action | Shut Down, Clear All, app download and call screens | On (with touch navigation, on by default) | Emulator | Nothing says a touch was ignored |
| [Swipe right in Weather](guide.md#design-corrections) goes back | Weather app | On | Emulator | None recorded |
| [Workout screens](guide.md#design-corrections): clearer detected workout and countdown | Workout app | On | Tests, emulator | None recorded |

### Screen and light

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Sunset to sunrise dark mode](guide.md#sunset-to-sunrise-dark-mode) | *Settings > Themes > Dark Mode*, color backlight | Off | Tests; message seen in the emulator | Uses 6:00 to 18:00 until the phone sends times |
| [Lit backlight stays on with touch](guide.md#backlight-and-touch) in Quiet Time | *Settings > Quiet Time > Backlight > Light on touch* | Acts only when that row is Off (it is On) | Tests | The row does not say this |
| [Music clock size](guide.md#music-clock-size) follows the status bar style | *Settings > Notifications > Clock & Music* | On; visible after choosing a style other than Default | Tests | None recorded |
| [Dark theme legibility](guide.md#design-corrections) | Factory reset, group header, download errors | On, in the dark theme | Emulator | Round screens not evaluated |
| [Texts no longer cut off](guide.md#design-corrections) | Shut down question, Auto-Lock hint | On | Tests, emulator | English only |
| [Alarm and audio animations](guide.md#design-corrections) | Alarm dismissal, Call Audio menu | On | Emulator | None recorded |

### Battery and charging

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Charge limit](guide.md#charge-limit): stops charging at 80% or 90% and runs from USB power | *Settings > System > Charge Limit* | Off | Tests; menu seen in the emulator | **Never tried on a real charger**; no screen says the limit is holding the charge |
| [Steadier battery percentage timing](guide.md#compass-and-battery-percentage): fractions of a second are counted | Battery percentage | On | Tests | The value may read slightly differently than before |

### Health

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Health detail without data](guide.md#design-corrections): says why a figure is missing | Activity, sleep and heart rate details | On | Tests | English only; the summary card still shows a dash |
| [Blood oxygen for apps](guide.md#blood-oxygen-for-apps) | SDK; measuring is set in *Settings > Health > SpO2* | On for apps; SpO2 measuring is Off | Tests | Needs a measured value to read |
| [Blood oxygen on the watch](guide.md#blood-oxygen-on-the-watch): the last reading and its time | Health app heart rate detail, last page | Shown; SpO2 measuring is Off | Tests | Last reading only, forgotten on restart; not a medical reading |

### Apps and SDK

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [App download errors](guide.md#design-corrections): cause and remedy | App install screen | On | Tests, emulator | English only |
| [Launcher memory fix](guide.md#launcher-memory-fix): no restart with the app list open | App list | On | Tests | None recorded |
| [Microphone gain](guide.md#microphone-gain): apps can set it, and the Time 2 default is higher | SDK; microphone permission in the phone app | On | Tests | Not tried with a microphone |
| [Compass reading](guide.md#compass-and-battery-percentage) waits for the sensor | Compass apps | On | Build | Not tried on a watch |
| [Bluetooth accessories for apps](../sdk/ble_central.md), such as heart rate straps | SDK | Not in the standard firmware | Tests | Needs `CONFIG_BT_CENTRAL`, which no board sets |

### Under the hood

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| Backlight LED write skipped when the color is unchanged | Internal, no effect on use | On | Targeted tests | Saving not measured |
| Usage statistics: Bluetooth timers and once-a-second watchfaces counted correctly | Internal, no effect on use | On | Tests | None recorded |
| Compass heading in the emulator | `qemu_pebble` apps | Emulator only | Tests | Not tried in the emulator here |
| Test resource snapshots: script and check | Test workflow | On | Tests | None recorded |
| Music position log | Diagnostic log | On | Build | None recorded |
| Music integration test waits for the position | Integration tests | Test only | Not run | None recorded |
| [Rust driver classes](../samples/rust/index.md) | Rust code | Not in the standard firmware | Tests and build for the C parts | Rust part not built |
| RAM error check on PAC55xx | Another development board | Not on Time 2 | Not built | None recorded |
| [`pblprog-sifli` programmer documentation](../programmers/pblprog_sifli.md) | Documentation | Not firmware | Site not built | None recorded |
| Experimental release for Pebble Time 2 | `.github/workflows/vibbleos-release.yml` | Runs only on a `v*-vibble*` tag | Never run | No release is published |

New texts added by VibbleOS are in English only. Related pages:
[install and go back](install.md), [battery and power saving](battery.md),
[visual review notes](design/Review-notes.md) and
[local microphone reference](../reference/local-microphone.md).

## Where each change comes from

| Change | Source | Original author |
| --- | --- | --- |
| Sunset to sunrise dark mode | upstream PR 2923 | Will Garza |
| Missing emoji | upstream PR 3412 | Valentin Semirulnik |
| No lone timestamp on round cards | upstream PR 3486 | Joshua Jun |
| Microphone gain | upstream PR 3484 | Joshua Jun |
| Button lock | upstream PR 1838 | Andreas Unterkircher |
| Auto-dismiss in Quiet Time | upstream PR 2989 | Eric Migicovsky |
| Music clock size | upstream PR 3193 | Thomas Wayne McCarthy |
| Backlight and touch | upstream PR 3316 | Pal Marci |
| Call Audio | upstream PR 3429 | Eric Migicovsky |
| Blood oxygen for apps | upstream PR 2200 | Russell York |
| Gentle wake | upstream PR 3258 | Oliver Bender |
| Smart alarm fixes | upstream PR 3112 | Justin Sunseri |
| Full caller name | upstream PR 3368 | Will Garza |
| Next notification peek | upstream PR 3194 | Thomas Wayne McCarthy |
| Larger emoji | upstream PR 2505 | Scott Anderson |
| Call app | upstream PR 3437 | Eric Migicovsky |
| App download errors | VibbleOS | VibbleOS |
| Health detail without data | VibbleOS | VibbleOS |
| Dark theme legibility | VibbleOS | VibbleOS |
| Texts no longer cut off | VibbleOS | VibbleOS |
| Swipe right in Weather | VibbleOS | VibbleOS |
| Workout screens | VibbleOS | VibbleOS |
| Alarm and audio animations | VibbleOS | VibbleOS |
| Launcher memory fix | upstream PR 3488 | Angel Lopez |
| Stray touch protection | VibbleOS | VibbleOS |
| Clearer texts | VibbleOS | VibbleOS |
| Charge limit | upstream PR 1156, watch menu by VibbleOS | Shashvat Prabhu |
| Flags at a line end | VibbleOS | VibbleOS |
| Compass read timing | upstream commit 70ad674c8 | Gerard Marull-Paretas |
| Gauge and statistics fixes | VibbleOS (upstream reports 3473, 3474, 3475) | VibbleOS |
| Backlight LED write | VibbleOS | VibbleOS |
| Bluetooth accessories for apps | upstream PR 3454 | Scott Harrison |
| Compass in the emulator | upstream PR 3343 | Eric Migicovsky |
| Test resource snapshots | upstream PR 2555 | Scott Anderson |
| Music position log | upstream PR 2559 | Scott Anderson |
| Music integration test | upstream PR 2556 | Scott Anderson |
| Rust driver classes | upstream PR 3464 | Gerard Marull-Paretas |
| RAM error check on PAC55xx | upstream PR 3334 | Gerard Marull-Paretas |
| Programmer documentation | upstream PR 3126 | Eric Migicovsky |
| Experimental release for Pebble Time 2 | VibbleOS | VibbleOS |

**Code review:** the two blocks of imports and the changes made after them, up
to `c1a1bb315`, passed. The third block of imports passed, up to `4d0f7aadf`, and
so did the design corrections and the clearer texts, up to `0fabda1f0`, and the
charge limit with the compass, battery and line end fixes, up to `7c5991219`.

## Test log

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
- Clearer texts (`0fabda1f0`): build for `obelix@pvt` passed; tests, 690 of
  690, passed; screens seen in the emulator.
- Charge limit, compass, battery and statistics fixes, and line ends (up to
  `920c3a9e5`): build for Pebble Time 2 passed; tests, 691 of 691, passed; the
  charge limit menu and the line ends seen in the emulator. None of it tried on
  a watch or a charger.
- First run on a real watch: `v4.48.0-1593-g035f5c192` was installed on a
  Pebble Time 2 and reported to work without problems in a first use. Features
  were not checked one by one, so their status stays as listed. Calls, touch,
  battery over several days and going back to the official firmware are still
  to be checked.

## Adding an entry

Add one row per landed change to the list at the top, and one to *Where each
change comes from*, in the same pull request that lands it or right after:

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| *Example only: name and one sentence* | *Settings > Menu* | *Off* | *Tests* | *One short line* |

- State only what was actually done, and name the board or watch.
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
