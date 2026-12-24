# Visual review notes: not on `main` yet

Findings and wording from the VibbleOS visual review, on emulator captures of
candidate builds. **Nothing on this page describes what `main` does today.** Move
each item to {doc}`../features` when its change lands.

## Larger emoji font (upstream PR 2505)

Seen on an Emery candidate build (`d81cb936f`), not on a watch.

- Single emoji are readable.
- Emoji sequences are only partly supported: a family shows as separate people,
  the rainbow flag splits in two, both national flags tried show a generic
  symbol, and a keycap shows as the plain digit 1.
- There is no equivalent capture without the change, so these limits are not
  attributed to it.

## Proposed wording

Proposals only: none of these strings is in the code because of this review.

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
