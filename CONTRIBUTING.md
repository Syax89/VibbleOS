# Contributing to VibbleOS

Contributions written with AI agents are welcome, including ones where the
person never typed a line of code. What we ask in exchange is honesty about
what was tested.

## The flow

1. Fork [Syax89/VibbleOS](https://github.com/Syax89/VibbleOS) and branch from
   `vibble-integration`, where VibbleOS changes land. Name the branch
   `vibble-<topic>`, e.g. `vibble-gentle-wake`.
2. Let your agent read [`AGENTS.md`](AGENTS.md), then describe what you want.
   Keep one feature or fix per pull request.
3. Run the checks you can and write down the results.
4. Open the pull request **against `Syax89/VibbleOS`, branch
   `vibble-integration`**. GitHub preselects the original PebbleOS repository
   as the base of a fork: change it.

Issues are disabled on this repository, so a pull request is also the place to
propose an idea or report a problem.

## Declare your testing

The pull request template asks what you ran: build, unit tests, emulator, real
watch, human review. "Not run" is a fine answer; a claim that was not checked
is not.

For user interface changes, add a screenshot
(`pbl emulator screenshot` writes `build/screenshot.png`).

Changes to drivers, Bluetooth, power management, firmware update, recovery or
flash layout need a test on a real watch before anyone should rely on them; the
emulator does not model that hardware. Say so clearly if you could not test.

## Commits

- Title: `area: short description`.
- Add `Assisted-by: LLM` to commits written with AI help.
- `Signed-off-by` certifies the
  [Developer Certificate of Origin](docs/community/contributing.md), so only a
  person adds it, for themselves (`git commit -s`). An agent never signs off
  in someone's name.
- The commit checks inherited from PebbleOS reject a commit without a sign-off,
  with a one-word author name or with a GitHub `noreply` email address. A red
  check for one of these does not stop you from opening the pull request.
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
