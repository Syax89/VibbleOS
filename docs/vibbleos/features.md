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
- **On a real watch,** no feature has been checked one by one. A build of the
  1.0.0 code was reported to work on a Pebble Time 2, with a finding on *Shake to
  close*; a later trial build added one on blood oxygen. The *Tried* column
  lists *watch* only where a feature was singled out.

### Notifications and messages

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Notification actions](guide.md#notification-actions) (1.0.1) | Hold Select for two seconds to dismiss all eligible alerts. Mute an app from its iPhone notification. | No new setting | Unit tests for the hold threshold and mute storage results | No physical watch or iPhone test |
| [Auto-dismiss in Quiet Time](guide.md#auto-dismiss-in-quiet-time): notifications can leave the screen by themselves | *Settings > Quiet Time > Notifications* | Off | Tests | Longest menu label not checked for width |
| [Next notification peek](guide.md#next-notification-peek): a down arrow and a banner show the next one | Notification pop-ups and cards, rectangular screens | On | Emulator | Round screens unchanged |
| [Larger emoji](guide.md#larger-emoji): emoji as big as the text | *Settings > Display > Text Size > Larger* | Only with that text size | Emulator | Some flags and combined emoji draw wrongly |
| [Flags at a line end](guide.md#flags-at-a-line-end): no more repeated word piece or extra flag | Message text | On | Tests, emulator | Other flag limits remain |
| [Dictation keeps the last word](guide.md#more-fixes): records 0.3 s after you stop | Dictation | On | Tests | Never tried with a real microphone |
| [Dictation lock](guide.md#dictation-lock) (1.0.1): waits 2.5 s before stopping, or records through a pause (upstream PR 3529) | Dictation, Up or padlock while it says *Listening* | On | Upstream tests and our unit tests pass; voice integration test not run | Short vibration on lock added by VibbleOS; no unlock in the same dictation; 15 s limit not shown; Italian Time 2 screens not captured |
| [Missing emoji](guide.md#missing-emoji): 42 emoji no longer show as boxes | Message text | On | Tests | Rendering not checked on a screen |
| [No lone timestamp](guide.md#no-lone-timestamp-on-round-cards) on a last page | Round watches only, not Time 2 | On | Tests | Not checked on round hardware |
| [Shake to close](guide.md#shake-to-close): shaking the wrist takes the notification off the screen | *Settings > Notifications > Shake to Close* | Off | Tests, emulator, watch (Time 2) | In 1.0.0 the wrist movement that lights the screen can also close it (changed on `main`, not released or tried on a wrist); walking or gestures may too |
| [Call light separate](guide.md#call-light-separate) (1.0.1): calls can light the screen even with notification light off (upstream PR 3511) | *Settings > Notifications > Call Backlight* | On, as calls already light the screen | Upstream tests; not tried on a Time 2 | Phone app has no control for it yet |
| [Watchface notification strip](guide.md#watchface-notification-strip) (1.0.1): notifications slide up at the bottom and leave the clock visible (PebbleOS 3505) | *Settings > Notifications > Watchface Strip* | Off | Targeted unit tests and `obelix@pvt` build pass on Mac Studio; not seen on a screen | Round screens not evaluated; watchfaces that ignore the free area may cover the clock; power not measured; phone app has no control for it yet |

### Calls

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Call Audio](guide.md#call-audio): pick the phone or a headset during a call | Call screen, touch watches | On; shown when the phone app reports a headset | Tests | No real call tried |
| [Full caller name](guide.md#full-caller-name) instead of initials | Incoming call screen | On | Tests | Not checked on a screen |
| [Call app](guide.md#call-app): dial a number or a favourite from the watch | *Call* in the app list | Experimental: not in the standard firmware | Tests in part | No call tried |
| [Hands-free calls and iOS Call Back](guide.md#call-app): call audio on the watch | *Settings > System > Developer > Calls > Hands-free Calls* | Experimental: not in the standard firmware | Tests | No call tried |

### Alarms

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Gentle wake](guide.md#gentle-wake): the vibration grows gradually | *Alarms >* an alarm *> Gentle wake* | Off, per alarm; hidden while Vibration is off | Tests; menu seen in the emulator | The 2 minute ramp itself not tried |
| [Skip the next alarm](guide.md#skip-the-next-alarm): one ring skipped, the alarm stays on | *Alarms >* a repeating alarm *> Skip Next* | On; skips only when you choose | Tests, emulator | New Italian subtitle not checked on a screen |
| [Smart alarm fixes](guide.md#smart-alarm-fixes): rings on time, and shows as a basic alarm without activity tracking | *Alarms* and the timeline | On | Tests; list and timeline seen in the emulator | Timeline may keep the old title for a while |

### Buttons and touch

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Hold on the watchface](guide.md#hold-on-the-watchface): opens the app menu or a chosen action, once the screen is awake (1.0.1) | *Settings > Quick Actions* | **On**, app menu, touch watches | Tests, emulator (ring shown while holding) | Not tried on a watch; accidental starts unknown |
| [Reorganised Settings](guide.md#menus-in-101): everyday entries first, *Quick Actions* on the first page, new *Buttons & Gestures* and *Battery* menus (1.0.1) | *Settings* | On | Tests, emulator | Not tried on a watch |
| [Quicker menus](guide.md#menus-in-101) (1.0.1): assigned gestures first, direct action or app list titled with the gesture, list switch at the bottom, Settings and app list remember positions | *Settings*, *Settings > Quick Actions*, app list | On | Tests, emulator (Italian and English) | Not tried on a watch; opened from the watchface, the app list starts from the top after 60 s away, and after a restart |
| [Button lock](guide.md#button-lock): locks buttons and touch, by hand or automatically | *Settings > Buttons & Gestures > Button lock* and *Quick Actions* | Off | Tests; pop-ups seen in the emulator | Setup split between two screens; no hint when the locked screen is tapped |
| [Hide notifications](guide.md#hide-notifications) (*Privacy Lock* in 1.0.0): no notification pop-ups while locked | *Settings > Buttons & Gestures > Button lock* | Off; needs an unlock gesture first | Tests, emulator | **Not security**: no PIN, a restart unlocks; calls and alarms still show |
| [Plainer names](guide.md#menus-in-101) in Settings, Health, alarms and notification actions, in English and Italian (1.0.1) | Menus and notifications | On | Tests, with the Italian catalog built in | Not tried on a watch; cut texts not checked again after the last renaming |
| [Stray touch protection](guide.md#stray-touch-protection): no accidental shut down, clear or call action | Shut Down, Clear history, app download and call screens | On (with touch navigation, on by default) | Emulator | Nothing says a touch was ignored |
| [Swipe right in Weather](guide.md#design-corrections) goes back | Weather app | On | Emulator | None recorded |
| [Workout screens](guide.md#design-corrections): clearer detected workout and countdown | Workout app | On | Tests, emulator | None recorded |
| [Notices that stay](guide.md#notices-that-stay) until closed, and close with a tap (1.0.1) | *Still mode*, *Sunset to Sunrise*, heart rate results | On | Tests, emulator | A tap on the text now counts as the check on every notice of this kind |
| [Clearer labels](guide.md#still-mode) (1.0.1): what [Still mode](guide.md#still-mode) stops, [charging paused](guide.md#charge-limit), [hidden heart rate](guide.md#heart-rate-in-manual-workouts), [sunset default](guide.md#sunset-to-sunrise-dark-mode), [no compatible watchface](guide.md#watchface-saver), *Quick Actions* | Settings, Workout, charging | On | Tests, emulator | Not tried on a watch |

### Screen and light

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Motion light and night window](guide.md#motion-light): wrist movement lights the screen, off while asleep and at night, brightness follows the room in all presets. It does not depend on the light preset, also has a Quick Action, and the motion sensor stops asking for light while the light cannot come on | *Settings > Display > Wake on motion* | On in all presets; night 22:00–07:00 | Targeted unit tests and obelix/experimental builds on Mac Studio | Not tried on a watch; sleep state updates every few minutes; times are fixed hours, not sunrise/sunset |
| [Sunset to sunrise dark mode](guide.md#sunset-to-sunrise-dark-mode) | *Settings > Display > Dark Mode*, color backlight | Off | Tests; message seen in the emulator | Uses 6:00 to 18:00 until the phone sends times |
| [Lit backlight stays on with touch](guide.md#backlight-and-touch) in Quiet Time | *Settings > Quiet Time > Light While Silent > Light on touch* | Acts only when that row is Off (it is On) | Tests | The row does not say this |
| [Music clock size](guide.md#music-clock-size) follows the status bar style | *Settings > Notifications > Clock & Music* | On; visible after choosing a style other than Default | Tests | None recorded |
| [Dark theme legibility](guide.md#design-corrections) | Factory reset, group header, download errors | On, in the dark theme | Emulator | Round screens not evaluated |
| [Dark dialogs and windows](guide.md#dark-mode-dialogs-and-windows) (1.0.1): black instead of gray in dark mode (upstream PR 3513) | Automatic with *Settings > Display > Dark Mode* | Off, with dark mode | Upstream tests; not tried on a Time 2 | Upstream screens from smaller emulators |
| [Backlight colour on the watch](guide.md#backlight-colour) (1.0.1): 12 colours, night colour and hours (upstream PR 3519) | *Settings > Display > Backlight Color* | Current colours; *Use night colour* Off | Upstream tests; not tried on a Time 2 | Circadian mode (upstream PR 3521) not included; phone colour outside the 12 shows as *Custom* |
| [Night colour fade](guide.md#night-colour-fade) (1.0.1): Instant, Gradual or following the sun (upstream PR 3520) | *Settings > Display > Backlight Color > Colour change*, with *Use night colour* On | Instant, as before | Upstream tests; no-timer checks when off; not tried on a Time 2 | Uses the phone's current weather location, with fallback to night hours; power not measured |
| [Texts no longer cut off](guide.md#design-corrections) | Shut down question, Auto-Lock hint | On | Tests, emulator | Layout checked in English; the Auto-Lock hint also in Italian |
| [Alarm and audio animations](guide.md#design-corrections) | Alarm dismissal, Call Audio menu | On | Emulator | None recorded |
| [VibbleOS start-up logo](guide.md#start-up-logo) | While the Time 2 starts | On | Build | Never seen on a real start; recovery keeps the old logo |

### Language

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Italian built into Time 2 firmware](guide.md#italian-language), chosen on the watch | *Settings > Display > Language > Italiano* | Built in on Time 2; English on other boards | Unit tests; emulator: menu, switching, old Italian pack listed once, other packs still listed | Not tried on a watch; old `.pbl` file left in place but ignored; listed as `it_CH` |

### Battery and charging

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Charge limit](guide.md#charge-limit): stops charging at 80% or 90% and runs from USB power | *Settings > Battery > Charge limit* | Off | Tests; menu and paused screen seen in the emulator | **Never tried on a real charger**; only a 3 second *Charging paused* screen (1.0.1) says the limit is holding the charge |
| [No screen wake at the end of a charge](guide.md#more-fixes) when the cable state has not changed (1.0.1) | Charging | On | Tests | Not tried on a watch |
| [Watchface Saver](guide.md#watchface-saver): groundwork for watchfaces to stop animating | *Settings > Display > Watchface Saver* | Off | Tests; menu seen in the emulator | **No watchface known to support it**, so the row is disabled in 1.0.1 and a choice left on from 1.0.0 is switched off; no effect or saving seen |
| [Steadier battery percentage timing](guide.md#compass-and-battery-percentage): fractions of a second are counted | Battery percentage | On | Tests | The value may read slightly differently than before |

### Health

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [Daily step summary](guide.md#daily-step-summary) waits while you walk | Timeline entry always; pop-up alert only with activity alerts, turned on in the phone app | Timeline entry on; activity alerts off by default | Unit tests | Waits for five consecutive minutes below 40 steps per minute. Expires at local midnight. Not tried on a watch |
| [Health detail without data](guide.md#design-corrections): says why a figure is missing | Activity, sleep and heart rate details | On | Tests | The summary card still shows a dash |
| [Sleep with heart rate](guide.md#sleep-and-heart-rate): a reading proves the watch is worn (1.0.1) | Automatic with *Health tracking* and *Heart rate checks* on | On; acts only with readings | Tests, computer simulation | Can count a bit more waking time as sleep; *Still mode* stops the timed readings; not tried on a wrist |
| [Automatic worn check](guide.md#sleep-and-heart-rate): one heart rate reading when sleep is in doubt, also during *Still mode* (1.0.1) | Automatic with *Health tracking* and *Heart rate checks* on | On | Tests | Green light also on a bedside table; sleep accuracy and battery use not measured; not tried on a wrist |
| [Short naps with heart rate](sleep.md#short-naps-with-heart-rate) (experimental) | `CONFIG_VIBBLE_NAP_HEART_RATE` | **Experimental: off by default, not in the standard firmware; on in trial packages from `prova27`** | Tests | Heart rate does not prove sleep; still on a sofa with low heart rate can count; not tried on a wrist |
| [Measure heart rate now](guide.md#measure-heart-rate-now) (1.0.1) | *Health >* heart rate detail | On; measures only when asked | Tests, emulator | A successful reading never seen; enters the day's chart and zones but does not count for sleep (from code and tests); not tried on a watch |
| [Last night](guide.md#last-night): sleep time and battery at both ends (1.0.1); the day's sleep totals leave naps out too | *Health >* sleep detail, first page | On | Tests (images with sample values) | Not seen in the emulator or on a watch |
| [Heart rate in manual workouts](guide.md#heart-rate-in-manual-workouts) follows *Active heart rate* | *Settings > Health > Active heart rate* | **Off: manual workouts record no heart rate**; 1.0.1 says so in the row and once in *Workout* | Tests, emulator | Not tried on a watch |
| [Eight more workout types](guide.md#workout-types) (1.0.1) | *Workout*; activity card in *Health* for *TODAY'S WORKOUTS* | On | Tests | The official phone app leaves the new types out; not tried in the emulator or on a watch |
| [Blood oxygen for apps](guide.md#blood-oxygen-for-apps) | SDK; measuring is set in *Settings > Health > Oxygen* | On for apps; oxygen measuring is Off | Tests | Needs a measured value to read |
| [Blood oxygen on the watch](guide.md#blood-oxygen-on-the-watch): last reading, and today's chart on a detail screen (chart in 1.0.1) | A card of its own in the Health app; tap or Select for the detail | Card listed also with oxygen off, with a button to turn it on; measuring is Off | Tests, emulator (without a reading), watch (Time 2) | The card once stayed on *Yesterday* (cause not confirmed); today only; *Still mode* leaves gaps; in 1.0.1 timed readings also run with a flat wrist when the heart rate says the watch is worn (not tried on a watch); not a medical reading |
| [Measure blood oxygen now](guide.md#blood-oxygen-on-the-watch) (1.0.1) | *Health >* blood oxygen detail | Button *Measure oxygen*; with oxygen off the button turns it on, and a notice says how long a reading can take; measures only when asked | Tests, emulator (without a reading), watch (Time 2) | On the one watch tried, a reading came out only on the fourth attempt, cause unknown; the two minute wait, the filling progress bar and the *Uncertain reading* warning (only at the end) are not tried on a watch; not a medical reading |
| [Sleep and sensor diary](guide.md#diary-in-the-watch-log) in the watch log (1.0.1) | Watch log; no screen | On with *Health tracking* | Tests | Download from the phone app not tried; daily count restarts with the watch |

### Apps and SDK

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| [App download errors](guide.md#design-corrections): cause and remedy | App install screen | On | Tests, emulator | None recorded |
| [Launcher memory fix](guide.md#launcher-memory-fix): no restart with the app list open | App list | On | Tests | None recorded |
| [Microphone gain](guide.md#microphone-gain): apps can set it, and the Time 2 default is higher | SDK; microphone permission in the phone app | On | Tests | Not tried with a microphone |
| [Compass reading](guide.md#compass-and-battery-percentage) waits for the sensor | Compass apps | On | Build | Not tried on a watch |
| [Apps can send again](guide.md#more-fixes) after a failed message | Apps that talk to the phone | On | Tests | None recorded |
| [Tall menu items are drawn](guide.md#more-fixes) | Menus in apps | On | Tests | Not seen on a screen |
| [Minute history](guide.md#more-fixes) from the middle of a minute | Health data for apps | On | Tests | None recorded |
| [Vibration strength for apps](guide.md#more-fixes) | SDK | On | Build | Never tried on a watch |
| [VibbleOS version number](guide.md#version-number-and-updates), and [manual updates](releases.md) | *Settings > System > Information*, which also says whether *Experimental* options are on | On in release builds | Tests; emulator with the earlier two part number | Update from a phone not confirmed |
| [Watchface Saver API](guide.md#watchface-saver): apps can tell when the saver is active | SDK revision 126 | On for apps; the settings are Off | Tests | No watchface known to use it |
| [Bluetooth accessories for apps](../sdk/ble_central.md), such as heart rate straps | SDK | Not in the standard firmware | Tests | Needs `CONFIG_BT_CENTRAL`, which no board sets |

### Under the hood

| Feature | Where | Default | Tried | Known limits |
| --- | --- | --- | --- | --- |
| Backlight LED write skipped when the color is unchanged | Internal, no effect on use | On | Targeted tests | Saving not measured |
| Bluetooth TX wait sleeps in light WFI instead of spinning | Internal, no effect on use | On | Tests | Not tried on a watch; saving not measured |
| Usage statistics: Bluetooth timers and once-a-second watchfaces counted correctly | Internal, no effect on use | On | Tests | None recorded |
| [Two small battery savings](guide.md#more-fixes): light sensor and incoming app messages | Internal | On | Tests | Saving not measured |
| [Driver fixes](guide.md#more-fixes): screen, speaker, motor, sensors, backlight, touch, Bluetooth and battery recover better from errors | Internal, no control changes | On | Tests for some parts; the others have no test of their own | Never tried on a watch; no saving measured |
| [Small power savings](guide.md#more-fixes): shorter fast Bluetooth mode after connecting, fewer writes | Internal | On | Tests in part | Saving not measured |
| [Microphone released after a recording error](guide.md#more-fixes) (1.0.1) | Internal, no control changes | On | Tests | Not tried on a watch |
| [Bluetooth security fixes](guide.md#more-fixes) (1.0.1, upstream PR 3514) | Internal, no control changes | On | Tests | Not tried on a watch; if the phone forgot the watch, [forget the phone on the watch too](guide.md#pairing-again) |
| [Dictation kept when a notification covers it](guide.md#more-fixes) (1.0.1) | Dictation | On | Tests | Not tried on a watch |
| [Time shown at once after a time zone or hour change](guide.md#more-fixes) (1.0.1) | Watchface | On | Tests | Not tried on a watch |
| [Sound, screen and contacts driver fixes](guide.md#more-fixes) (1.0.1) | Internal, no control changes | On; contacts only with experimental hands-free | Tests | Not tried on a watch; no power measured |
| [Driver fixes](guide.md#more-fixes) (1.0.1): rare error cases across the Time 2 drivers | Internal, no control changes | On | Unit tests; one start on a Time 2, about ten minutes of log without errors | The fixes themselves not tried on a watch; in the second pass random numbers may only be read outside interrupt handlers |
| [Sleep and steps with apps that read motion often](guide.md#more-fixes) (1.0.1) | Internal, no control changes | On | Tests, not for the sensor restart | Not tried on a watch |
| [Experimental power options](battery.md#experimental-power-options): fewer wake-ups, sensor and audio changes (1.0.1) | `CONFIG_VIBBLE_POWER_EXPERIMENTS` | **Off; in no release; on in trial packages from `prova27`** | Tests, build | One trial package gave a [black screen](black-screen.md), from a change now removed; the rest not judged, no power measured |
| [Shared minute wake-up](battery.md#shared-minute-wake-up): one timer for six services that wake every minute | `CONFIG_VIBBLE_MINUTE_WAKEUPS` | **Off; in no release; on in trial packages from `prova27`** | Tests | Not tried on a watch; a late minute update would delay the clock check, activity minute, battery sample, dark mode or watchface minute tick; saving not measured |
| [Heart sensor off while Health is open](guide.md#measure-heart-rate-now) (1.0.1) | Health app | On | Tests | Saving not measured |
| [Night report](guide.md#diary-in-the-watch-log) from the watch diary | `tools/night_report.py`, on a computer | Run by hand | Tests with made-up lines | Never run on a real diary |
| [Performance measurements](performance.md#measure-again): start phases, CPU time, wake-ups, component on-time, flash and RAM | `CONFIG_VIBBLE_PERF` (off by default), `perf` shell command, `tools/perf_report.py` | Off; in no release; on in trial packages from `prova32` | Unit tests; emulator baseline | Never tried on a watch; cycles are estimated from CPU time; touch time is an estimate |
| Italian text fit check | `CONFIG_GRAPHICS_TEXT_CLIP_LOG` and an emulator test | Off; developers only | Emulator | Covers only the screens it walks |
| [Time 2 `pvt2` revision](../boards/obelix/index.md), with a different display | `obelix@pvt2` | Not in VibbleOS releases | Build | No such unit to try; never install it on a `pvt` watch |
| Compass heading in the emulator | `qemu_pebble` apps | Emulator only | Tests | Not tried in the emulator here |
| Test resource snapshots: script and check | Test workflow | On | Tests | None recorded |
| Music position log | Diagnostic log | On | Build | None recorded |
| Music integration test waits for the position | Integration tests | Test only | Not run | None recorded |
| [Rust driver classes](../samples/rust/index.md) | Rust code | Not in the standard firmware | Tests and build for the C parts | Rust part not built |
| RAM error check on PAC55xx | Another development board | Not on Time 2 | Not built | None recorded |
| [`pblprog-sifli` programmer documentation](../programmers/pblprog_sifli.md) | Documentation | Not firmware | Site not built | None recorded |
| Experimental release for Pebble Time 2 | `.github/workflows/vibbleos-release.yml` | Runs only on a `v*-vibble*` tag | Run on GitHub for 1.0.0 | The published files have not been installed on a watch |

The firmware is in English; Time 2 builds include Italian, chosen on the watch, and optional packs from the phone can translate it too. Related pages:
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
| Dark dialogs and windows | upstream PR 3513 | Joseph Mearman |
| Call light separate | upstream PR 3511 | Vladislav Lapin |
| Backlight colour on the watch | upstream PR 3519 | Joseph Mearman |
| Night colour fade | upstream PR 3520 | Joseph Mearman |
| Dictation lock and action bar touch fixes | upstream PR 3529 | Eric Migicovsky |
| Watchface notification strip | VibbleOS (PebbleOS issue 3505) | VibbleOS |
| Bluetooth security fixes | upstream PR 3514, from Apache NimBLE | Ave Özkal, Joshua Jun, Apache NimBLE authors |
| Dictation kept when a notification covers it | upstream PR 3509 | Vladislav Lapin |
| Time after a time zone or hour change | VibbleOS (upstream report 3507) | VibbleOS |
| Sound, screen and contacts driver fixes | VibbleOS (upstream reports 3523, 3524, 3526) | VibbleOS |
| Driver fixes | VibbleOS | VibbleOS |
| Sleep and steps with apps that read motion often | VibbleOS | VibbleOS |
| Texts no longer cut off | VibbleOS | VibbleOS |
| Swipe right in Weather | VibbleOS | VibbleOS |
| Workout screens | VibbleOS | VibbleOS |
| Alarm and audio animations | VibbleOS | VibbleOS |
| Launcher memory fix | upstream PR 3488 | Angel Lopez |
| Stray touch protection | VibbleOS | VibbleOS |
| Clearer texts | VibbleOS | VibbleOS |
| Charge limit | upstream PR 1156, watch menu by VibbleOS | Shashvat Prabhu |
| Flags at a line end | VibbleOS | VibbleOS |
| Driver fixes | VibbleOS | VibbleOS |
| Small power savings | VibbleOS | VibbleOS |
| Compass read timing | upstream commit 70ad674c8 | Gerard Marull-Paretas |
| Gauge and statistics fixes | VibbleOS (upstream reports 3473, 3474, 3475) | VibbleOS |
| Skip the next alarm | VibbleOS (upstream report 939) | VibbleOS |
| Heart rate in manual workouts | VibbleOS (upstream report 3444) | VibbleOS |
| Dictation keeps the last word | VibbleOS (upstream report 1423) | VibbleOS |
| Apps can send again | VibbleOS (upstream report 3446) | VibbleOS |
| Tall menu items | VibbleOS (upstream report 2723) | VibbleOS |
| Minute history | VibbleOS (upstream report 2771) | VibbleOS |
| Vibration strength for apps | upstream PR 3497 | Joseph Mearman |
| Hide notifications | VibbleOS (upstream report 1429) | VibbleOS |
| Watchface Saver | VibbleOS (upstream report 663) | VibbleOS |
| Blood oxygen on the watch | VibbleOS | VibbleOS |
| Sleep with heart rate and automatic worn check | VibbleOS | VibbleOS |
| Clearer labels | VibbleOS | VibbleOS |
| Sleep and sensor diary | VibbleOS | VibbleOS |
| Notices that stay, Charging paused screen, Last night, Measure heart rate now | VibbleOS | VibbleOS |
| Night report and text fit check | VibbleOS | VibbleOS |
| Time 2 `pvt2` revision and its display | upstream commits ede5aa5f2, f1236437c, 0a1b1bc4b | Gerard Marull-Paretas |
| Microphone release after an error | VibbleOS | VibbleOS |
| Experimental sensor options | VibbleOS; wrist tilt program from an STMicroelectronics example (BSD-3-Clause) | STMicroelectronics (wrist tilt program) |
| Shake to close | VibbleOS | VibbleOS |
| Version number and release files | VibbleOS | VibbleOS |
| Light sensor saving | VibbleOS | VibbleOS |
| Incoming app message saving | part of upstream PR 2805 | Jonah May |
| Italian language (built in on Time 2, also packed as `.pbl`) | PebbleOS community translation (Apache-2.0), with VibbleOS texts | PebbleOS Italian translators |
| Start-up logo | VibbleOS | VibbleOS |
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
charge limit with the compass, battery and line end fixes, up to `7c5991219`, and
the alarm, workout, language and logo changes, up to `cf86f5b7b`. The version
number, Privacy Lock and Watchface Saver, up to `06ecbe858`, and the blood oxygen
page and shake to close, up to `30cde3993`, passed on two separate branches.
The two together with the final Italian texts, up to `eb94cd365` and including
the developer shell fix, and the new blood oxygen page, up to `53d47f625`,
passed too, and so did the blood oxygen card that replaced that page, at
`075bb6af3`, and the driver fixes, at `21e0e52dc`, and the second round of driver
fixes with the three part version number, at `53195dd10`. The clearer labels,
microphone fix, sensor options and diary passed at `657b0a8ce`, and the new
Health and charging screens, shorter Italian texts, `pvt2` port and further
power options at `9b36e30e6`.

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
- Skip the next alarm, workout heart rate, Italian pack, start-up logo and the
  other changes up to `cf86f5b7b`: firmware built for Pebble Time 2; tests, 691
  of 691, passed; the alarm, workout and Italian screens seen in the emulator.
  The logo was checked in the built file only. Nothing tried on a watch.
- Version number, Italian pack label, Privacy Lock and Watchface Saver (up to
  `06ecbe858`): firmware and recovery firmware built for Pebble Time 2; tests,
  693 of 693, passed; the version line, menus and locked notifications seen in
  the emulator. No compatible watchface.
- Blood oxygen page and shake to close (up to `30cde3993`): firmware built for
  Pebble Time 2; tests, 692 of 692, passed; screens seen in the emulator, with no
  blood oxygen value.
- The two entries above together, with the final Italian texts (up to
  `8b4419e96`): firmware and recovery firmware built for Pebble Time 2, developer
  shell built for three models; tests, 694 of 694, passed; the new screens seen
  in Italian in the emulator at normal and large text. Nothing tried on a watch.
- Developer shell fix (`b1a6e7b04`): the developer shell did not build with
  Privacy Lock; it was then built for three models. It is part of the run above.
- New blood oxygen page (up to `53d47f625`): firmware, recovery firmware and
  developer shell (three models) built for this commit; tests, 694 of 694,
  passed; the page states seen in Italian in the emulator, the percentage with a
  made-up value. Nothing tried on a watch.
- Blood oxygen card instead of the page (`075bb6af3`): firmware, recovery
  firmware and developer shell (three models) built for Pebble Time 2 and the
  emulator; tests, 697 of 697, passed; the card without a reading and the order
  of the cards seen in Italian in the emulator. Nothing tried on a watch.
- Driver fixes (up to `21e0e52dc`): firmware and recovery firmware built for
  Pebble Time 2, developer shell for three models; tests, 698 of 698, passed. On
  GitHub the tests and builds passed, except three macOS native builds that were
  cancelled. Nothing tried on a watch.
- Second round of driver fixes, small power savings and version 1.0.0
  (`53195dd10`): firmware and recovery firmware built for Pebble Time 2,
  developer shell for three models; tests, 699 of 699, passed. A dry run of the
  release built both slots, the merged file and the Italian pack. On GitHub the
  tests, firmware, recovery, emulator, app SDK, network and Nix checks passed;
  the display driver sample did not link (fixed afterwards in `52122b5c3`, one
  build setting that leaves the Time 2 firmware unchanged) and two macOS native
  builds did not start. Nothing tried on a watch.
- Release [1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0), 24 December
  2026: a build of `53195dd10` was tried on a Pebble Time 2 and reported to work,
  without a feature by feature check; the wrist movement that lights the screen
  was found to also close a notification with *Shake to Close* on. The release
  workflow then passed on GitHub at `8495c4700` and published the files, which
  have not been installed on a watch.
- Shake to close and the screen light (`cc05b82d5`, after 1.0.0): firmware,
  recovery firmware and developer shell built; tests, 699 of 699, passed. Not
  tried on a wrist.
- First run on a real watch: `v4.48.0-1593-g035f5c192` was installed on a
  Pebble Time 2 and reported to work without problems in a first use. Features
  were not checked one by one, so their status stays as listed. Calls, touch,
  battery over several days and going back to the official firmware are still
  to be checked.
- Automatic worn check (`b8fba3228`): firmware and recovery firmware built for
  Pebble Time 2, developer shell for three models; tests, 704 of 704, passed, on
  the same code before the merge. Not tried on a wrist.
- Clearer labels, microphone fix, sensor options and diary (up to `657b0a8ce`):
  tests, 709 of 709, passed, with firmware, recovery firmware and developer shell
  builds, before a last build guard and format change; firmware for Time 2 and
  two other boards rebuilt at that commit; Time 2 firmware also built with the
  experimental option on; screens seen in the emulator. Nothing tried on a watch.
- Notices that stay, Charging paused screen, Last night, Measure heart rate
  now, shorter Italian texts, `pvt2` port, night report and further power
  options (`9b36e30e6`): tests, 713 of 713, passed at `36dc6a96a`; the one
  later commit adds the night report, whose 9 tests passed. Firmware, recovery
  and developer shell builds passed, also with the experimental options on. An
  emulator walk in Italian at the largest text found no cut text. On GitHub,
  the checks passed except the recovery and factory firmware builds: one
  factory build failed at a source update step and another was cancelled.
  Nothing tried on a watch.

- Ports from PebbleOS, backlight colour and on-demand blood oxygen (up to
  `41d6f1f8d`): tests, 717 of 717, passed; the checks on GitHub passed. On a
  Time 2 only the blood oxygen reading is recorded, as above.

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
