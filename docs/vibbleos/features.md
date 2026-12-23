# Features added on top of PebbleOS

Only changes that have landed on `vibble-integration` are listed. Proposals are
written as "upstream PR 1234", on purpose without `#` or a link, so that nothing
here notifies the upstream repository.

Status levels are defined in {doc}`index`.

## Landed

### For the wearer

| Feature | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Gentle wake | Per-alarm option (off by default): the alarm vibration starts weak and grows to full strength | upstream PR 3258 | Oliver Bender | Builds; in the emulator the "Gentle Wake: Off" menu entry appears (toggle and vibration not tried) |
| Smart alarm fixes | A smart alarm with activity tracking off rings at its set time; reloading no longer repeats or skips an occurrence | upstream PR 3112 | Justin Sunseri | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Full caller name | The incoming call screen shows the whole name when it fits, instead of initials; names up to 63 bytes are kept | upstream PR 3368 | Will Garza | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Launcher memory fix | Keeping the app list open while notifications arrive no longer restarts the watch | upstream PR 3488 | Angel Lopez | Builds (`obelix@pvt`, `qemu_pebble/m33`) |

### Under the hood

| Change | What it does | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| Music position log | Logs the raw values when the track position comes out negative, to diagnose a rare fault | upstream PR 2559 | Scott Anderson | Builds (`obelix@pvt`, `qemu_pebble/m33`) |
| Music integration test | The test waits for the reported position instead of reading it once | upstream PR 2556 | Scott Anderson | Integration test not run |
| Rust driver classes | Adds Rust access to clocks, charger, flash, sensors, LEDs, haptics, backlight and more | upstream PR 3464 | Gerard Marull-Paretas | C parts build (`obelix@pvt`, `qemu_pebble/m33`); Rust not built |
| RAM error check on PAC55xx | Turns on RAM error correction on a development board; not a Pebble Time 2 change | upstream PR 3334 | Gerard Marull-Paretas | Not built for its board |
| Programmer documentation | Tells the two `pblprog-sifli` boards apart and adds photos | upstream PR 3126 | Eric Migicovsky | Documentation only, site not built |

Block merged up to `dc4cf9d7e`. Its unit tests are still to be reported, and none of
these has been tried on a real watch.

## Adding an entry

Add one row per landed change, in the same pull request that lands it or right
after:

| Feature | What it does for the wearer | Source | Original author | Status |
| --- | --- | --- | --- | --- |
| *Example only* | *One sentence* | *upstream PR 0000, or VibbleOS* | *Name* | *Builds* |

- State the highest status actually reached, and name the board or watch.
- Keep the original author's name as it appears in the Git commits, without
  email address.
