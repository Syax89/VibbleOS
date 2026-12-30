# Visual review notes

What the VibbleOS visual and usability review found on the design corrections,
and the usability points still open. The corrections themselves are listed in the [feature list](../features.md). All of it rests on
emulator captures and tests: nothing was tried on a watch.

## Verdict (`74160ee5c`)

- The visual review passed. The contrast of the download error text, the last
  open item, measures 7.46:1 in the dark theme and 9.04:1 in the light one.
- The usability review agreed on the four points it was asked about.

## Remaining limits

- "Tracking off" on activity rarely appears.
- The Health summary card still shows a dash.
- "0M" was seen only in tests.
- The firmware texts are in English. The Time 2 firmware also has Italian built
  in; on other boards the optional Italian pack translates them.
- Round screens and the JavaScript error were not evaluated.

## Italian wording

The review proposed Italian texts for the health detail and the app download
errors. They are now in the [Italian texts](../guide.md#italian-language),
whose wording is the reference (`pebble/lang/it_IT/it_IT.po`).

For *Sunset to Sunrise* the pack reads *Tramonto–alba*, shortened so that it
fits at the largest text size, and *Group by sender* now reads "Raggruppa
mittenti". The other labels the review proposed, "Opzioni luce" and the shorter
"Luce" for Flint (the small black and white screen), are not in the pack as
such.

## Menu by menu

The wording of every menu, with proposals, is in [menu texts](Menu-texts.md).

## Open usability points (1.0.1, `0fb3ff23d`)

A second review, on 26 December 2026, of screenshots, one watch log and the code.
No emulator run and nothing tried on a wrist: touch, timing and readability are
still to be checked. The five points below were open, in order of priority.
The menu text changes of 26 December (oxygen card and name, progress bar,
warning only at the end, phone action labels, Health off) answer them in the
code; none was tried on a wrist.

| # | What the wearer meets | Proposed change | Based on |
| --- | --- | --- | --- |
| 1 | With *SpO2* off (the default) blood oxygen cannot be found in the Health app, and it is labelled *SpO2* | Say in the package notes where to turn it on; use "Ossigeno" as the main name in Italian | Code; screenshots |
| 2 | *Measure now* can run for two minutes with no sign of how long is left (one measurement on a watch took about a minute and a half) | A progress arc or bar, and "up to 2 minutes" under the hint | Code; watch log |
| 3 | *Uncertain reading* opens over the screen while the measurement is still running, and says to try again | During the measurement, a line on the same screen; the full box only for the final result | Code |
| 4 | *Dismiss* and *Dismiss All* also remove the notification on the phone, Back does not, and the labels do not say so | Labels that name the phone; make the first use hint say the difference and the real hold time | Code |
| 5 | With Health off, the watch setting is *Health Tracking* but the Health app speaks of *Pebble Health* and sends you to the phone; the other rows do not answer a tap | One name, the path on the watch too, and an answer on tap | Code; screenshots |

Smaller: *Notification Duration* mixes short and long unit names in Italian, two
*Display* entries are unclear, and *Sleep Algorithm* lists two names with no
explanation.

Working well in the same review: the start has no empty wait, settings that are
unavailable say why, the blood oxygen screens are clear and centred, and the
Italian pack covers the screens checked.
