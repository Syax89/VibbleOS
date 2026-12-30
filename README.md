![VibbleOS, independent firmware for Pebble Time 2](docs/vibbleos/images/header.png)

VibbleOS is an independent community fork of
[PebbleOS](https://github.com/coredevices/PebbleOS) for the Pebble Time 2. It
adds everyday features to the watch and is **open to vibecoding**: you can build
a feature by asking an AI agent to write the code.

**[Download 1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0)**
· [Install and go back](docs/vibbleos/install.md)
· [How to use the features](docs/vibbleos/guide.md)
· [Changelog](CHANGELOG.md)
· [In italiano](docs/vibbleos/release-notes.md#in-breve-in-italiano)

It is not affiliated with or endorsed by Core Devices.

> [!WARNING]
> This is experimental firmware: a bad one can leave a watch unable to start.
> Read the [installation and recovery guide](docs/vibbleos/install.md) and keep
> the official firmware file at hand before you install anything.

## Where it stands

| Version | State |
| --- | --- |
| [1.0.0](docs/vibbleos/release-notes.md) | Released on 24 December 2026 as an experimental pre-release |
| [1.0.1](docs/vibbleos/release-notes-1.0.1.md) | On `main`, **not released**: there is no file to download yet |

A build of the 1.0.0 code was tried on a Pebble Time 2 and reported to work.
Features were not checked one by one, and going back to the official firmware has
not been tried. The [feature list](docs/vibbleos/features.md) says how far each
one was tested.

## What you get

### In 1.0.0

- **Alarms:** skip only the next ring of a repeating alarm, or wake up to a
  vibration that grows gradually.
- **Notifications:** close one with two wrist shakes, peek at the next one, and
  hide them while the watch is locked. All but the peek are off by default.
- **Buttons and touch:** lock them, with protection against accidental taps.
- **Health:** your last blood oxygen reading on its own card, once you turn
  oxygen measuring on.
- **Screen:** dark mode from sunset to sunrise and bigger emoji.
- **Battery:** an optional charge limit of 80% or 90%, never tried on a real
  charger.
- **Italian:** built into the Time 2 firmware from 1.0.1: choose it on the watch;
  older builds take a language pack you can add and remove.

### Coming in 1.0.1

Most of this has not been tried on a watch.

- **Hold a finger on the watchface** to open the app menu.
- **Italian built in**, with no language file to load, and **Settings
  reorganised**, with plainer names in English and Italian.
- **Blood oxygen and heart rate on request**, with today's oxygen chart.
- **Sleep:** a *Last night* page, and a fix for sleep left uncounted with a
  watchface that reads motion often.
- **Notification strip** at the bottom of the watchface, off by default.
- **Light:** backlight colour and night colour chosen on the watch. Wrist
  movement lights the screen by default, but not at night or while you sleep.
- **Eight more workout types** (swimming, cycling, rowing and others). The
  official phone app does not record them.
- **Dictation lock** to keep recording through a pause.
- **Fixes** for Bluetooth security, fast scrolling and more.

### Know before you install

- In 1.0.0, with *Shake to Close* on, the wrist movement that lights the screen
  can also close a notification. It is off by default. A fix is on `main`, not
  tried on a wrist.
- Blood oxygen does not reach Apple Health or Health Connect: the Pebble phone
  app, in its public code of 22 December 2026, does not copy it there.
- No battery saving has been measured.

## Install

1. Download the official firmware first, so that you can go back:
   `normal_obelix_pvt_<version>.pbz` from the
   [PebbleOS releases](https://github.com/coredevices/PebbleOS/releases).
2. Download `VibbleOS-1.0.0-time2.pbz` from the
   [1.0.0 release](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0).
3. Open the Pebble app and follow the
   [install guide](docs/vibbleos/install.md#install).

VibbleOS is tried only on the Pebble Time 2 (`obelix_pvt`). The watch does not
update itself from VibbleOS: see [releases and updates](docs/vibbleos/releases.md).

## Add a feature with an AI agent

You do not need to write code.

1. Fork this repository and open your fork with your coding agent.
2. Describe what you want to the agent, for example:

   > Read `AGENTS.md`. I want the watch to … Tell me what you built, what you
   > tested and what you could not test.

3. Try it in the emulator, then open a pull request against `Syax89/VibbleOS`,
   branch `main`.

[`CONTRIBUTING.md`](CONTRIBUTING.md) has the full steps. "It compiles" is not
"it works on a watch": say what was checked.

## Try it without a watch

With the [dependencies and SDK installed](docs/getting_started/index.md):

```shell
git clone --recurse-submodules https://github.com/Syax89/VibbleOS
cd VibbleOS
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
pbl configure --board qemu_pebble/m33 pebble/apps/normal
pbl build
pbl run
```

## Screens

![Italian emulator screens: the Settings list, a Display menu, the blood oxygen chart with sample readings and the charging paused notice at 80%](docs/vibbleos/images/screens.png)

*Time 2 emulator, Italian, on the 1.0.1 code, with sample readings and battery level.*

## Documentation

| To | Read |
| --- | --- |
| Know the goals and test levels | [What VibbleOS is](docs/vibbleos/index.md) |
| Use a feature | [Guide](docs/vibbleos/guide.md) |
| See every change, its default and how far it was tried | [Feature list](docs/vibbleos/features.md) |
| Try a build on your wrist | [Watch check](docs/vibbleos/watch-check.md) |
| Recover from a black screen | [Black screen](docs/vibbleos/black-screen.md) |
| Design anything on screen | [Graphic and interaction standard](docs/vibbleos/design/Standard.md) |
| Guide your AI agent | [`AGENTS.md`](AGENTS.md) |
| Report a vulnerability | [Security policy](SECURITY.md) |

## Credits and license

VibbleOS is built on PebbleOS by Core Devices and the PebbleOS contributors,
which grew out of the open-sourced Pebble firmware. It is distributed under the
[Apache License 2.0](LICENSE); file headers and third-party components keep
their own notices. VibbleOS changes many PebbleOS files: the Git history shows
which ones and when. Authors of imported changes are listed in the
[feature list](docs/vibbleos/features.md) and stay the authors in the Git
history.

The general PebbleOS documentation is in [`docs/`](docs/index.md) and is
published by the upstream project at <https://pebbleos.readthedocs.io>.
