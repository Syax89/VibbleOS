![VibbleOS, independent firmware for Pebble Time 2](docs/vibbleos/images/header.png)

VibbleOS is an independent community fork of
[PebbleOS](https://github.com/coredevices/PebbleOS) for the Pebble Time 2, **open
to vibecoding**: building features by asking AI agents to write the code. Among
the additions: skip the next alarm without changing your schedule, dismiss a
notification with two wrist shakes, or read your last blood oxygen value
in Health.

It is not affiliated with or endorsed by Core Devices.
[Apache-2.0 license](LICENSE).

**[VibbleOS 1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0)** is out, as an experimental pre-release. A build of
the same code was tried on a Pebble Time 2 and reported to work; features were
not checked one by one, and going back to the official firmware has not been
tried. Known limit: with *Shake to Close* on, the wrist movement that lights the
screen can also close a notification.

> [!WARNING]
> Firmware can leave a watch unable to start. Read the
> [status of each feature](docs/vibbleos/features.md) and the
> [installation and recovery guide](docs/vibbleos/install.md) before you flash
> anything: "it compiles" is not "it works on a watch".

![Italian emulator screens showing Shake to Close off, Watchface Saver unavailable, blood oxygen with no data and charging paused at 80%](docs/vibbleos/images/screens.png)

*Time 2 emulator, Italian. From left to right on the development version:
Notifications, Display, blood oxygen and the charge limit notice.*

## Start here

- [What VibbleOS is](docs/vibbleos/index.md): goals, how changes land and how to read
  test status.
- [Install on a Pebble Time 2](docs/vibbleos/install.md): also how to go back to
  the official firmware.
- [Using the new features](docs/vibbleos/guide.md): where each one is and how to
  use it.
- [Features added on top of PebbleOS](docs/vibbleos/features.md): every feature
  in one list, with its default, how far it was tried and where it comes from.
- [Changelog](CHANGELOG.md): what landed, in order.
- [Graphic and interaction standard](docs/vibbleos/design/Standard.md): how
  screens, buttons, touch and motion should behave.
- [`AGENTS.md`](AGENTS.md): the guide your AI agent reads (code map, commands,
  safety rules).
- [`CONTRIBUTING.md`](CONTRIBUTING.md): AI-written contributions are welcome.
- [Security policy](SECURITY.md): how to report a vulnerability.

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
