# Install on a Pebble Time 2

> **Experimental firmware.** A bad firmware can leave a watch unable to start.
> Install it only if you can do without the watch for a while.

VibbleOS is tried only on the **Pebble Time 2** (board `obelix_pvt`). If the
phone app says the board does not match, stop: the file is not for your watch.

One first install on a real Time 2 (`v4.48.0-1593-g035f5c192`) was reported to
work in general use, and so was, later, a build of the 1.0.0 code. Features were
not checked one by one, and **going back to the official firmware has not been
tried yet**.

## Get the two files

**VibbleOS.** Download `VibbleOS-1.0.0-time2.pbz` from the
[VibbleOS 1.0.0 release](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0). For Italian,
also take `VibbleOS-1.0.0-italiano.pbl`
([how to use it](releases.md#updating-a-watch)).

To build the firmware yourself instead: a build of `main` shows
more than the release number on the watch, such as `1.0.0-57-g5b12852e`, so it
is not mistaken for a release. Set up the tools as in
[Getting started](../getting_started/index.md), but clone VibbleOS:
`git clone --recurse-submodules https://github.com/Syax89/VibbleOS`. The watch
has two firmware slots, so build both and merge them:

```shell
pbl configure --board obelix@pvt -DCONFIG_FIRMWARE_SLOT=0 -DCONFIG_RELEASE=y pebble/apps/normal
pbl build
pbl bundle

pbl -b build-slot1 configure --board obelix@pvt -DCONFIG_FIRMWARE_SLOT=1 -DCONFIG_RELEASE=y pebble/apps/normal
pbl -b build-slot1 build
pbl -b build-slot1 bundle

python3 pebble/tools/merge_pbz.py \
  --slot0-pbz build/normal_obelix_pvt_*_slot0.pbz \
  --slot1-pbz build-slot1/normal_obelix_pvt_*_slot1.pbz \
  --output build/normal_obelix_pvt.pbz
```

The file you built is `build/normal_obelix_pvt.pbz`. Use a clean `build`
folder, so that each pattern matches one file.

**The official firmware, to go back.** From the
[PebbleOS releases](https://github.com/coredevices/PebbleOS/releases), download
`normal_obelix_pvt_<version>.pbz` (the file without `_slot`). Do this before you
install VibbleOS.

## Install

1. Copy both files to the phone paired with the watch.
2. Charge the watch and the phone. Note the current version, shown on the watch
   in *Settings > System > Information*.
3. Update the Pebble app to version 2.0 or newer, then turn on *Settings > Show
   debug options*.
4. In *Devices*, tap your watch, then *Firmware Update Debug > Sideload FW*, and
   choose the VibbleOS file.
5. Keep the app open and the watch close until it restarts, then check the
   version again.

The Pebble app may offer an official update later. Accepting it would replace
VibbleOS. Whether the app does offer it has not been checked.

## Update VibbleOS

The watch does not update itself from VibbleOS. For a later release, download its
`.pbz` file and open it with the Pebble app:
[Releases and updates](releases.md). This path has not been confirmed yet.

## Go back to the official firmware

If the watch works, follow the same steps and choose the official file. From
reading the code of the firmware and the app, not tried on a watch:

- With app 2.0 or newer the watch first restarts into recovery mode, and the app
  goes on from there by itself.
- The watch keeps two copies of the firmware. **If after the restart it still
  shows VibbleOS**, enter recovery mode by hand with the steps below and install
  the official file.

## If the watch does not start

If the screen is black after a trial build, read
[If the screen stays black](black-screen.md) first: an older file may not start.

Use these steps also when it keeps starting VibbleOS although you installed the
official file. Once in recovery mode, the installed firmware is no longer used:
you have to install one, official or VibbleOS, before the watch works again.

1. **Restart:** hold *Back* for 15 seconds.
2. **Recovery mode:** hold *Back*, *Up* and *Select* together until the QR code
   screen appears. This can take 15 to 25 seconds.
3. In the Pebble app, forget the watch in *Devices*, and remove it from the
   phone's Bluetooth settings too.
4. In *Devices*, tap *+*, pair the watch again and accept the update, or install
   the official file.

These steps come from the official help pages on
[recovery mode](https://help.repebble.com/en/articles/14489518-recovery-sos-mode)
and
[restarting and resetting](https://help.repebble.com/en/articles/15403048-restarting-resetting-your-watch).
One Time 2 running VibbleOS was recovered from a black screen, without a record
of the exact steps. Neither the released file nor a build made
as above includes the bootloader or the recovery firmware.

### If the phone no longer finds the watch

If you tapped *Forget* on the phone but the watch still remembers it, pairing
again is ignored: the watch only accepts a new bond when it is open to pairing,
to protect it from nearby devices. On the watch open *Settings > Bluetooth*, tap
the phone's name, choose *Unpair phone* (*Forget* on 1.0.0) and close the
confirmation with the check. Then tap *+* in the Pebble app and pair again. This
comes from the code and has not been tried on a watch.
