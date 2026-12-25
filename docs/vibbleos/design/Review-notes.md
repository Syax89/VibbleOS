# Visual review notes

What the VibbleOS visual and usability review found on the design corrections.
The corrections themselves are listed in the [feature list](../features.md). All of it rests on
emulator captures and tests: nothing was tried on a watch.

## Verdict (`74160ee5c`)

- The visual review passed. The contrast of the download error text, the last
  open item, measures 7.46:1 in the dark theme and 9.04:1 in the light one.
- The usability review agreed on the four points it was asked about.

## Remaining limits

- "Tracking off" on activity rarely appears.
- The Health summary card still shows a dash.
- "0M" was seen only in tests.
- The firmware texts are in English; the optional Italian pack translates them.
- Round screens and the JavaScript error were not evaluated.

## Italian wording

The review proposed Italian texts for the health detail and the app download
errors. They are now in the [Italian language pack](../guide.md#italian-language-pack),
whose wording is the reference (`pebble/lang/it_IT/it_IT.po`).

For *Sunset to Sunrise* the pack reads *Tramonto–alba*, shortened so that it
fits at the largest text size, and *Group by Sender* is now "Per mittente", as
the review proposed. The other labels it proposed, "Opzioni luce" and the
shorter "Luce" for Flint (the small black and white screen), are not in the pack
as such.
