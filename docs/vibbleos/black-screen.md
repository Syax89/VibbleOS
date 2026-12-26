# If the screen stays black

For the Pebble Time 2. While the screen is black nothing can be installed: first
start **recovery mode** with the buttons, then install a package from the phone.

## Steps

1. **Charge** the watch for 10 to 15 minutes and leave it on the charger.
2. **Hold *Back*, *Up* and *Select* together** for at least 15 seconds, and do
   not let go until the recovery screen with a QR code appears (hold up to 25
   seconds). *Back* is the button on the left, *Up* and *Select* are the top and
   middle ones on the right. If the screen stays black, let go, wait 2 seconds
   and try again.
3. **Pair again.** In the Pebble app open *Devices*, tap the watch and *Forget*.
   Remove it from the phone's Bluetooth settings too, then tap *+*. If the app
   offers the official update and you want to stay on VibbleOS, do not accept it.
4. **Install a current VibbleOS package** with *Firmware Update Debug > Sideload
   FW* ([how](install.md#install)). Read [which file](#which-file-to-install)
   first.
5. When the watch works, check the *Firmware* line in
   *Settings > System > Information*, then **install the same file once more**,
   so that it also replaces the second copy of the firmware.

Holding *Back* alone is not enough: it restarts the watch with the firmware that
is already installed.

If the QR code never appears, take the watch off the charger, let the battery
run out completely (this can take days), charge it and start again. This has not
been tried.

While the watch is in recovery these steps are enough. Once it works normally,
see [If the phone no longer finds the watch](install.md#if-the-phone-no-longer-finds-the-watch).

## Which file to install

The watch keeps **two copies** of the firmware and starts the one with the
highest priority, which is not the version number. VibbleOS builds, releases
such as 1.0.0 included, are ranked by the time they were built: the newest wins.
The official firmware ranks below all of them. So an older VibbleOS file, or the
official one, can install correctly and the watch still start the faulty build
kept in the other copy.

Install a VibbleOS package built **after** the faulty one, with the power
experiments off. Do not go back to the official firmware or to 1.0.0 while the
faulty build may still be on the watch.

The recovery code in this source tree erases both copies when it starts
(`pebble/apps/common/core/init.c`), so by that code any package would work from
recovery. The recovery firmware on a watch is the one it left the factory with,
and its version has not been checked: do not count on it.

## What is known

| | |
| --- | --- |
| **Seen on a watch** | One Time 2 left black by a build with the power experiments was recovered by its wearer, who then installed two normal packages |
| **Not known** | Which step brought it back, and how long the buttons were held |
| **Read in the hardware diagram** | The output the experiment switched off (BUCK2 of the nPM1300 power chip) is the 3.3 V supply of the screen, touch, sensors and flash memory |
| **Read in the chip's datasheet and the code** | A long press of *Back* power-cycles the power chip; *Back*, *Up* and *Select* start recovery; how the two copies are ranked; recovery erases them |
| **Not tried** | Draining the battery; a release installed over a newer build |

## The cause

Between commits `c1cb92999` and `c11b8f1de` (its revert), a firmware built with
`CONFIG_VIBBLE_POWER_EXPERIMENTS` switched that supply off while starting. The
option is off in VibbleOS 1.0.0 and in every normal package. If you made such a
build, do not install it.

Before changing a power supply, check it on the hardware diagram: see
[Contributing](https://github.com/Syax89/VibbleOS/blob/main/CONTRIBUTING.md).
