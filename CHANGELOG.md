# Changelog

Changes VibbleOS adds on top of PebbleOS, newest first. Authors and test status
of each are in [the feature list](docs/vibbleos/features.md).

## Unreleased

On `vibble-integration`; built for Pebble Time 2, not tried on a real watch.

### Added

- Gentle wake: an alarm option whose vibration grows gradually (upstream PR 3258).
- Rust driver classes for clocks, charger, flash, sensors, LEDs, haptics,
  backlight and more; the Rust code is not built yet (upstream PR 3464).
- RAM error correction on the PAC55xx development board (upstream PR 3334).

### Changed

- The incoming call screen shows the caller's full name when it fits
  (upstream PR 3368).

### Fixed

- Smart alarm scheduling and state transitions (upstream PR 3112).
- Restart when notifications arrive with the app list open (upstream PR 3488).

### Internal and documentation

- Log raw values on a negative music position (upstream PR 2559).
- Music integration test waits for the position (upstream PR 2556).
- `pblprog-sifli` programmer documentation (upstream PR 3126).
- VibbleOS guides, contribution rules and pull request template.
