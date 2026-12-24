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
- The new texts are in English only.
- Round screens and the JavaScript error were not evaluated.

## Italian wording still to add

Proposals from the review; the code has the English texts only.

### Health detail

| English | Italian |
| --- | --- |
| 0 steps | 0 passi |
| No data available | Dati non disponibili |
| Tracking off | Monitoraggio disattivato |

### App download errors

| English: cause / remedy | Italian: cause / remedy |
| --- | --- |
| No phone reply / Check phone | Nessuna risposta / Verifica telefono |
| Phone busy / Try later | Telefono occupato / Riprova dopo |
| App not found / Check phone | App assente / Verifica telefono |
| Transfer failed / Try again | Invio fallito / Riprova |
| Offline / Check network | Offline / Verifica rete |
| Disconnected / Check Bluetooth | Disconnesso / Verifica Bluetooth |
| Incompatible JS / Check app | JS incompatibile / Verifica app |
| Install failed / Try again | Installazione fallita / Riprova |

### Labels

"Per mittente", "Opzioni luce" and "Tramonto–alba". On Flint, the small black and
white screen, Italian is tight: the proposed shorter label there is "Luce". The
dash in "Tramonto–alba" still has to be checked on screen.
