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

Each entry in {doc}`features` carries one of these levels. Each level only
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

- `AGENTS.md`: the guide for AI agents (code map, commands, safety rules).
- `CONTRIBUTING.md`: how to send a change.
- {doc}`design/Standard`: the graphic and interaction standard for anything on
  screen. It states the intended look and behavior; it does not say that the
  current code already does all of it.
- {doc}`design/Review-notes`: verdict, remaining limits and Italian wording still
  to add, from the visual review.
- {doc}`../getting_started/index`: installing the tools. Where it says to clone
  the PebbleOS repository, clone VibbleOS instead.

```{toctree}
:hidden:

features.md
design/Standard.md
design/Review-notes.md
```
