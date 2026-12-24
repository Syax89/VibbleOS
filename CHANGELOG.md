# Changelog

Changes VibbleOS adds on top of PebbleOS, newest first. Authors and test status
of each are in [the feature list](docs/vibbleos/features.md).

## Unreleased

On `main`. A first install on a Pebble Time 2
(`v4.48.0-1593-g035f5c192`) was reported to work; features were not checked one
by one on the watch.

### Added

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

- Clearer texts for existing features: the button lock message names touch and
  the unlock gesture; picking *Sunset to Sunrise* says where the times come from;
  *Gentle Wake* is listed only with vibration on; the Quiet Time row *Touch* is
  now *Light on touch* and the notification row *Status Bar* is *Clock & Music*;
  a smart alarm is shown as a basic one while activity tracking is off. New texts
  are in English only.
- App download errors say what happened and what to do, and Health details say
  why a figure is missing (new texts in English only).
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

- A flag emoji no longer leaves a piece of the next word, or a second flag, at
  a line end.
- Compass: the measurement is no longer read before it is ready.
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

### Internal and documentation

- Compass heading for apps in the emulator (upstream PR 3343).
- Script and check for the test resource snapshots (upstream PR 2555).
- Log raw values on a negative music position (upstream PR 2559).
- Music integration test waits for the position (upstream PR 2556).
- `pblprog-sifli` programmer documentation (upstream PR 3126).
- VibbleOS guides, contribution rules and pull request template.
- Guides to install on a Pebble Time 2, go back to the official firmware and
  use the new features.
- Guide to battery and power saving settings.
- One list of every feature with where it is, its default and how far it was
  tried.
- Graphic and interaction standard (`docs/vibbleos/design/`).
