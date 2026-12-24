# Visual review notes: not on `main` yet

Findings and wording from the VibbleOS visual review, on emulator captures of
candidate builds. **Nothing on this page describes what `main` does today.** Move
each item to {doc}`../features` when its change lands.

## Design changes: remaining limits

Reported for the candidate build with the design corrections (`57b3173a3`). The
final visual verdict is still pending, only for the contrast of the download
messages on the dark theme of Emery.

- "Tracking off" on activity rarely appears.
- The Health summary card still shows a dash.
- "0M" was seen only in tests.
- Italian text is tight on Flint, the small black and white screen; the proposed
  label there is "Luce".
- The new texts are in English only.
- Round screens and the JavaScript error were not evaluated.

## What the design changes add

To move to {doc}`../features`, with a usability review, when they land. The new
texts exist only in English.

- App download errors show a cause and a remedy, and a phone that does not reply
  has its own message.
- Health detail says why a value is missing.
- Better legibility in the dark theme: reset confirmation, notification group
  headers and download errors.
- The shutdown and Auto-Lock texts are no longer cut off.
- A right swipe goes back in Weather.
- Detected workout: three dots on the Down side, and a swipe cancels the
  countdown.
- A bin animation for a deleted alarm, and an animated audio output screen during
  a call.

## Proposed wording

Proposals from the visual review; none of them is on `main`.

### Health detail

| Case | English | Italian |
| --- | --- | --- |
| Valid measure, even zero (use the unit of the metric) | 0 steps | 0 passi |
| No data (the card keeps the dash) | No data available | Dati non disponibili |
| Tracking is known to be off | Tracking off | Monitoraggio disattivato |

### App download errors

Current layout, no new buttons. The slash marks a suggested line break. To be
checked on black and white and round screens before the strings are final.

| Case | English: cause / remedy | Italian: cause / remedy |
| --- | --- | --- |
| Timeout | No phone reply / Check phone | Nessuna risposta / Verifica telefono |
| Phone busy | Phone busy / Try later | Telefono occupato / Riprova dopo |
| App missing | App not found / Check phone | App assente / Verifica telefono |
| Transfer | Transfer failed / Try again | Invio fallito / Riprova |
| Network | Offline / Check network | Offline / Verifica rete |
| Bluetooth | Disconnected / Check Bluetooth | Disconnesso / Verifica Bluetooth |
| Incompatible JS | Incompatible JS / Check app | JS incompatibile / Verifica app |
| Other | Install failed / Try again | Installazione fallita / Riprova |

### Provisional Italian labels

"Per mittente", "Opzioni luce" and "Tramonto–alba". The dash in the last one
still has to be checked on screen, as does the room left for titles and
selection buttons.

### Call audio menu title

The pending design changes write the title as "Call Audio". `main` shows
"Call audio", and so does the guide: update the guide when those changes land.
