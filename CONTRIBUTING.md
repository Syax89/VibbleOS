# Contributing to VibbleOS

Contributions written with AI agents are welcome, including ones where the
person never typed a line of code. What we ask in exchange is honesty about
what was tested.

## The flow

1. Fork [Syax89/VibbleOS](https://github.com/Syax89/VibbleOS) and in your fork
   branch from `main`, the only branch of VibbleOS. Name yours
   `vibble-<topic>`, e.g. `vibble-gentle-wake`.
2. Let your agent read [`AGENTS.md`](AGENTS.md), then describe what you want.
   Keep one feature or fix per pull request. For a new feature the agent
   follows [this recipe](.agents/skills/add-feature/SKILL.md).
3. Run the checks you can and write down the results.
4. Open the pull request **against `Syax89/VibbleOS`, branch `main`**. GitHub
   preselects the original PebbleOS repository as the base of a fork: change it.
   It is merged only after tests and a review.

To propose an idea or report a problem, open an issue on `Syax89/VibbleOS`.

## Declare your testing

The pull request template asks what you ran: build, unit tests, emulator, real
watch, human review. "Not run" is a fine answer; a claim that was not checked
is not.

For user interface changes, add a screenshot
(`pbl emulator screenshot` writes `build/screenshot.png`).

Changes to drivers, Bluetooth, power management, firmware update, recovery or
flash layout need a test on a real watch before anyone should rely on them; the
emulator does not model that hardware. Say so clearly if you could not test.

**Check the schematic before you touch a power supply** (regulator, load switch,
power chip register or rail). Look up on the
[Time 2 hardware diagram](https://github.com/coredevices/hardware/blob/main/watch/Pebble%20Time%202%20(obelix)/2026-03-29%20Pebble%20Time%202%20(Obelix)%20Block%20Diagram%20and%20Pinout%20v2.pdf)
what it feeds, and say it in the commit. An output that the devicetree does not
mention is not unused: it may be on by default. Switching off one of them left a
real watch with a [black screen](docs/vibbleos/black-screen.md).

## Commits

- Title: `area: short description`.
- Add `Assisted-by: LLM` to commits written with AI help.
- `Signed-off-by` certifies the
  [Developer Certificate of Origin](docs/community/contributing.md), so only a
  person adds it, for themselves (`git commit -s`). An agent never signs off
  in someone's name.
- Unlike PebbleOS, the commit checks here do not require a sign-off, and accept
  one-word author names and GitHub `noreply` email addresses (`.gitlint`).
- When you bring in someone else's change, keep them as its author and keep
  their sign-off.

## License

Contributions are under the [Apache License 2.0](LICENSE). New source files
need the SPDX header described in
[Conventions](docs/development/conventions.md). Only submit code you have the
right to submit, and never commit secrets or personal data.

## Sending something to PebbleOS itself

The upstream project has its own, stricter rules, including a thorough manual
review of AI-assisted code: read
[its contribution guidelines](docs/community/contributing.md) first. VibbleOS
being more relaxed does not change what upstream accepts.
