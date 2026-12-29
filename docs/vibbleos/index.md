# What VibbleOS is

VibbleOS is a community fork of
[PebbleOS](https://github.com/coredevices/PebbleOS), the operating system of
Pebble smartwatches. It has two goals:

- **Ship features sooner.** Changes proposed upstream and not yet merged can be
  brought into VibbleOS, with their original authors credited.
- **Be open to vibecoding.** Anyone can ask an AI agent for a feature and
  contribute the result. The repository carries the instructions agents need,
  and every change says how far it was tested.

The reference watch is the Pebble Time 2 (board `obelix`, platform Emery). The
rest of the tree still comes from PebbleOS; other boards are inherited and not
necessarily tested here.

It is not affiliated with or endorsed by Core Devices.

## How changes land

`main` is the only branch: it holds PebbleOS plus the VibbleOS changes. Work
happens on local branches or contributors' forks and is merged into `main` after
tests and a review. PebbleOS changes are brought in from the upstream
repository, which VibbleOS never writes to.

## Test status

Each entry in the [feature list](features.md) carries one of these levels. Each level only
claims what it says.

| Status | Meaning |
| --- | --- |
| Not built | Merged in the tree, never compiled here |
| Builds | The firmware compiles; behavior not checked |
| Unit tested | The related tests pass on the host |
| Emulator | Seen working in QEMU, which does not model real hardware |
| Watch | Seen working on a real watch, model stated |

## Baseline

Checked in December 2026 on the PebbleOS code VibbleOS started from, on Ubuntu
26.04 x86_64 with PebbleOS SDK 0.1.21:

| Check | Result |
| --- | --- |
| Release build for `obelix@pvt` | Builds |
| Unit tests (`pbl test -j6`) | 675 of 675 passed |
| `qemu_pebble/m33` build and boot, without a display | Reaches the watchface, buttons open the menu |
| Rust applications, recovery firmware, real watch | Not tried |

## Working on it

- [Install on a Pebble Time 2](install.md), and how to go back.
- [If the screen stays black](black-screen.md): recovery mode and which file to
  install.
- [Releases and updates](releases.md): version numbers and how a watch gets a new one.
- [Using the new features](guide.md): where each one is and what it does.
- [Watch check](watch-check.md): one page of yes or no questions for a try on a
  wrist.
- [Battery and power saving](battery.md): the settings that matter.
- [Sleep tracking](sleep.md): how it works, its limits and what could improve it.
- [Firmware timing](performance.md): start and response times, and what is
  measured and what is not.
- `AGENTS.md`: the guide for AI agents (code map, commands, safety rules).
- `CONTRIBUTING.md`: how to send a change.
- [Graphic and interaction standard](design/Standard.md): the graphic and interaction standard for anything on
  screen. It states the intended look and behavior; it does not say that the
  current code already does all of it.
- [Visual review notes](design/Review-notes.md): verdict and remaining limits
  from the visual review.
- [Menu texts](design/Menu-texts.md): which menu entries a wearer cannot work
  out, with proposed wording.
- [Getting started](../getting_started/index.md): installing the tools. Where it says to clone
  the PebbleOS repository, clone VibbleOS instead.

```{toctree}
:hidden:

install.md
black-screen.md
releases.md
guide.md
watch-check.md
battery.md
sleep.md
performance.md
hardware-sources.md
features.md
design/Standard.md
design/Review-notes.md
design/Menu-texts.md
```
