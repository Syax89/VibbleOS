# Releases and updates

## Version numbers

VibbleOS has its own release number, separate from PebbleOS: 1.0, 1.1, 2.0 and
so on. The watch shows it in *Settings > System > Information* as
`VibbleOS 1.0`.

The git tag, which the phone app shows, is `vX.Y.Z-vibbleN.M`, for example
`v4.48.4-vibble1.0`:

| Part | Meaning |
| --- | --- |
| `4.48.4` | PebbleOS base number. Apps and the phone app compare it, so it must not go backwards |
| `1.0` | VibbleOS release number |

The base starts one patch above the newest official release, so that the phone
app does not take VibbleOS for an older firmware. It is not a claim that the
official release with that number is included.

## Updating a watch

The watch does not update by itself. The Pebble phone app only looks for updates
on the official server, and it has no setting for another source.

1. On GitHub, open *Watch > Custom > Releases* on the VibbleOS repository to
   hear about new releases.
2. On the phone, download `VibbleOS-<number>-time2.pbz` from the
   [releases page](https://github.com/Syax89/VibbleOS/releases).
3. Open the file with the Pebble app and confirm. Keep the watch close until it
   restarts.
4. Check the number in *Settings > System > Information*.

So that the app does not put the official firmware back, leave automatic
firmware updates off and turn on *Disable FW update notifications* in its watch
settings.

These steps were read in the app's source code and have not been tried with a
VibbleOS release.

## Making a release

Only the maintainer does this: pushing the tag publishes the release.

1. Merge into `main` and wait for its checks to pass.
2. Pick the numbers, then create an annotated tag and push it:

```shell
git tag -a v4.48.4-vibble1.0 -m "VibbleOS 1.0" origin/main
git push origin v4.48.4-vibble1.0
```

The `VibbleOS release` workflow runs the unit tests, builds both firmware slots
and the Italian pack, and publishes them as an experimental pre-release.
