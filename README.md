<h1>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/vibbleos/images/ritmo-dark-theme.svg">
    <img alt="VibbleOS" src="docs/vibbleos/images/ritmo-light-theme.svg" width="360">
  </picture>
</h1>

VibbleOS is a community fork of [PebbleOS](https://github.com/coredevices/PebbleOS),
the operating system of Pebble smartwatches, **open to vibecoding**: building
features by asking AI agents to write the code. Its reference watch is the
Pebble Time 2.

It is an independent fork, not affiliated with or endorsed by Core Devices.

> [!WARNING]
> Firmware can leave a watch unable to start. Read the
> [status of each feature](docs/vibbleos/features.md) before you flash
> anything: "it compiles" is not "it works on a watch".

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
