# Features added on top of PebbleOS

Only changes that have landed on `vibble-integration` are listed. Proposals are
written as "upstream PR 1234", on purpose without `#` or a link, so that nothing
here notifies the upstream repository.

Status levels are defined in {doc}`index`.

## Landed

### For the wearer

| Feature | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Button lock | Locks buttons and touch, with an unlock combo (off by default), two Quick Launch actions (lock buttons, toggle auto-lock) and auto-lock | upstream PR 1838 | Andreas Unterkircher | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Auto-dismiss in Quiet Time | Notifications arriving during Quiet Time now dismiss themselves **by default**; an existing choice is kept | upstream PR 2989 | Eric Migicovsky | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Music clock size | The music app clock follows the notification status bar style | upstream PR 3193 | Thomas Wayne McCarthy | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Backlight and touch | In Quiet Time, touching keeps an already lit backlight on | upstream PR 3316 | Pal Marci | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Call audio | On touch watches, an audio route menu when the phone app reports a headset. Hands-free calls and iOS Call Back are **off in the standard builds** (they need `CONFIG_EXPERIMENTAL_FEATURES`) | upstream PR 3429 | Eric Migicovsky | Menu builds (`obelix@pvt`, `qemu_pebble/m33`), hands-free not built; no call tried |
| Blood oxygen for apps | Apps can read the latest SpO2 value (SDK revision 122) | upstream PR 2200 | Russell York | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Gentle wake | Per-alarm option (off by default): the alarm vibration starts weak and grows to full strength | upstream PR 3258 | Oliver Bender | Unit tested; in the emulator the "Gentle Wake: Off" menu entry appears (toggle and vibration not tried) |
| Smart alarm fixes | A smart alarm with activity tracking off rings at its set time; reloading no longer repeats or skips an occurrence | upstream PR 3112 | Justin Sunseri | Unit tested |
| Full caller name | The incoming call screen shows the whole name when it fits, instead of initials; names up to 63 bytes are kept | upstream PR 3368 | Will Garza | Unit tested |
| Launcher memory fix | Keeping the app list open while notifications arrive no longer restarts the watch | upstream PR 3488 | Angel Lopez | Unit tested |

### Under the hood

| Change | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Bluetooth accessories for apps | Apps can connect to Bluetooth LE accessories such as heart rate straps (SDK revision 123). **Off in the standard builds**: no board sets `CONFIG_BT_CENTRAL` | upstream PR 3454 | Scott Harrison | Not built (option off) |
| Music position log | Logs the raw values when the track position comes out negative, to diagnose a rare fault | upstream PR 2559 | Scott Anderson | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Music integration test | The test waits for the reported position instead of reading it once | upstream PR 2556 | Scott Anderson | Integration test not run |
| Rust driver classes | Adds Rust access to clocks, charger, flash, sensors, LEDs, haptics, backlight and more | upstream PR 3464 | Gerard Marull-Paretas | C parts unit tested and built; Rust not built |
| RAM error check on PAC55xx | Turns on RAM error correction on a development board; not a Pebble Time 2 change | upstream PR 3334 | Gerard Marull-Paretas | Not built for its board |
| Programmer documentation | Tells the two `pblprog-sifli` boards apart and adds photos | upstream PR 3126 | Eric Migicovsky | Documentation only, site not built |

Listed up to `ed5b7b5a7` of `vibble-integration`.

- First block (up to `dc4cf9d7e`): release build for `obelix@pvt` and unit
  tests, 677 of 677, passed.
- Second block (up to `ed5b7b5a7`): release build for `obelix@pvt` passed; the
  unit tests did not compile (`test_ble_central`) and the fix is being retested.
- Nothing has been tried on a real watch.

## Adding an entry

Add one row per landed change, in the same pull request that lands it or right
after:

| Feature | What it does for the wearer | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| *Example only* | *One sentence* | *upstream PR 0000, or VibbleOS* | *Name* | *Builds* |

- State the highest status actually reached, and name the board or watch.
- Keep the original author's name as it appears in the Git commits, without
  email address.
