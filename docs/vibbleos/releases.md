# Releases and updates

## Version numbers

VibbleOS has its own release number, separate from PebbleOS, in three parts:
1.0.0, 1.0.1, 1.1.0, 2.0.0 and so on. The number to look at is the *Firmware*
line in *Settings > System > Information*. 1.0.0 shows `VibbleOS 1.0.0` there;
from 1.0.1 it shows only the number, such as `1.0.1`, with a *Package* line
below.

The first release is **[VibbleOS 1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0)**,
published on 24 December 2026 as an experimental pre-release. See its
[release notes](release-notes.md). 1.0.1 is not released yet; its
[draft notes](release-notes-1.0.1.md) are being prepared.

The *Recovery* line and the phone app may show the technical number instead,
which is the git tag `vX.Y.Z-vibbleN.M.P`, for example `v5.0.0-vibble1.0.0`:

| Part | Meaning |
| --- | --- |
| `5.0.0` | Number that apps and the phone app compare, so it must not go backwards |
| `1.0.0` | VibbleOS release number |

VibbleOS uses its own 5.x line, above the official 4.48.3, so that the official
server does not offer to replace it. On 24 December 2026 the public endpoint
offered nothing for `v5.0.0-vibble1.0`, the earlier two part form of the number;
it was not asked again for `1.0.0`. It is not a claim about which official
release is included. If the official numbers ever reach 5, raise ours.

## Updating a watch

The watch does not update by itself. The Pebble phone app only looks for updates
on the official server, and it has no setting for another source.

1. On GitHub, open *Watch > Custom > Releases* on the VibbleOS repository to
   hear about new releases.
2. On the phone, download `VibbleOS-<number>-time2.pbz` from the
   [releases page](https://github.com/Syax89/VibbleOS/releases).
3. Open the file with the Pebble app and confirm. Keep the watch close until it
   restarts.
4. Check the *Firmware* line in *Settings > System > Information*.

The only file needed is that one: from 1.0.1 on, Italian is built into the
Time 2 firmware, chosen under *Settings > Display > Language*. For 1.0.0, also
take `VibbleOS-1.0.0-italiano.pbl`, opened the same way; its licence is in
`VibbleOS-1.0.0-italiano-LICENSE.txt`. The language is labelled `it_CH`
(1.0.0 shows this code under *Information*). This is on purpose: the phone app
replaces a pack labelled `it_IT` with the official one.

So that the app does not put the official firmware back, leave automatic
firmware updates off and turn on *Disable FW update notifications* in its watch
settings.

If the watch runs a build newer than the file you open (for example a trial
build, whose *Firmware* line ends in a number of commits and a code, such as
`1.0.0-57-g5b12852e`, over the 1.0.0 release), the older file may not start: the
watch ranks VibbleOS builds by the time they were built, and the official
firmware below all of them. Go through
[recovery mode](install.md#if-the-watch-does-not-start) instead. This is read in
the code and has not been tried.

These steps were read in the app's source code and have not been confirmed with
the published 1.0.0 files.

## Making a release

Only the maintainer does this: pushing the tag publishes the release.

1. Merge into `main` and wait for its checks to pass.
2. Try that exact code on a watch, including the way back to the official
   firmware. For 1.0.0 the code was tried on a Time 2; the way back was not.
3. Pick the numbers, then create an annotated tag on a commit of `main` and push
   it:

```shell
git tag -a v5.0.0-vibble1.0.1 -m "VibbleOS 1.0.1" origin/main
git push origin v5.0.0-vibble1.0.1
```

The `VibbleOS release` workflow runs the unit tests, builds both slots and
publishes the watch bundle as an experimental pre-release; no separate Italian
pack is built or attached (from 1.0.1 Italian is in the Time 2 firmware). Debug
symbols and log dictionaries are kept with the workflow run.
