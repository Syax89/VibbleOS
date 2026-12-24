<!--
Base repository must be Syax89/VibbleOS, branch main.
Write "upstream PR 1234": no "#1234", upstream links or @mentions, they notify people there.
No personal data, tokens, serial numbers or unredacted logs: this repository is public.
-->

## What changes

<!-- What the person wearing the watch notices, or "internal only". -->

## How to use it

<!-- New features only: where it is, the steps, on or off by default.
     It gets a UX review and goes into docs/vibbleos/features.md. -->

## Source

<!-- Written for VibbleOS, or "upstream PR 1234" with its original author. -->

## Testing

Write passed / failed / not run, and what you saw.

- Build for Pebble Time 2 (`obelix@pvt`):
- Unit tests (`pbl test`):
- Emulator (`qemu_pebble/m33`):
- Real watch (model):
- Human review of the code (yes / partly / no):

## Risk

- [ ] Touches bootloader, recovery, flash, firmware update, power or stored data
      (see "Before you touch these" in `AGENTS.md`)
- [ ] `docs/vibbleos/features.md` and `CHANGELOG.md` updated
