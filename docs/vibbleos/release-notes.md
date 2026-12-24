---
orphan: true
---

# VibbleOS 1.0.0: first release

Released on 24 December 2026 as an experimental pre-release, tag
`v5.0.0-vibble1.0.0`:
**[download VibbleOS 1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0)**.

**Experimental firmware, for the Pebble Time 2 only.** A bad firmware can leave a
watch unable to start. Install it only if you can do without the watch for a
while.

*[Versione breve in italiano](#in-breve-in-italiano)*

## What is different from the official firmware

The comparison is with PebbleOS 4.48.3, the latest official release on
24 December 2026. VibbleOS is built on the PebbleOS development code of
21 December 2026, so it also carries many changes that are in no official release
yet. The fixes of 4.48.3 are included.

VibbleOS adds, among other things:

- **Alarms:** skip only the next ring of a repeating alarm; *Gentle Wake*, where
  the vibration grows gradually; smart alarm fixes.
- **Battery:** an optional charge limit of 80% or 90%, off by default.
- **Buttons and touch:** button lock, off by default, and protection against
  accidental taps.
- **Privacy Lock**, off by default: no notification pop-ups while the watch is
  locked. **It is not security:** there is no PIN, a restart unlocks, and calls
  and alarms still show.
- **Shake to close**, off by default: two wrist shakes close a notification. See
  the [known limit](#known-limit).
- **Blood oxygen:** the last reading on its own card in the Health app, listed
  only while *SpO2* is on. Measuring is off by default.
- **Screen:** dark mode from sunset to sunrise, bigger emoji at the largest text
  size, missing emoji, clearer texts and a new start-up logo.
- **Notifications and calls:** a peek at the next notification, the full caller
  name, and an option to dismiss notifications by themselves in Quiet Time.
- **Italian:** an optional language pack that you can remove.
- **Fixes:** the last word of a dictation, apps that could no longer send
  messages to the phone, tall menu items, the compass, battery percentage timing
  and more, including how screen, motor, sensors, backlight, touch, Bluetooth
  and battery recover from errors.
- **Speaker:** a sound that starts at volume zero is heard if you raise the
  volume while it plays.
- **Small power savings, not measured:** the fast Bluetooth mode after
  connecting and reconnecting lasts 10 seconds instead of 30, and some writes
  that changed nothing are skipped.
- **For developers:** vibration strength, microphone gain, blood oxygen readings,
  a *Watchface Saver* API and, in special builds only, Bluetooth accessories.
  *Watchface Saver* (in *Settings > Display*, off by default) is groundwork: no
  watchface is known to use it, so today it changes nothing you can see.

The full list, with the authors of each change, is in the
[feature list](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/features.md).
How to use each one is in the
[guide](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/guide.md).

### Changes you will notice

- **Heart rate in workouts.** A workout started by hand no longer measures your
  heart rate unless you ask for it. To have it, turn on *Settings > Health >
  Health Tracking*, then *HR During Activity*. The sensor then uses more battery.
- **Version number.** *Settings > System > Information* reads `VibbleOS 1.0.0`.
- **Updates are manual.** For a later release, download its `.pbz` file and open
  it with the Pebble app. The watch does not update itself from VibbleOS
  ([releases and updates](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/releases.md)).

Not included: phone calls on the watch and the *Call* app, which are
experimental, and the trials on deeper power saving (clock, deep sleep, power
rails and watchdog).

## Known limit

**Shake to close and the screen light.** The wrist movement that lights the
screen can also close the notification, before you have read it. If that happens,
leave *Shake to Close* off (it is off by default). A change for 1.0.1 is on
`main`; it is not in 1.0.0 and has not been tried on a wrist.

## Tried and not tried

Before the release, a build of the same watch code was installed on one Pebble
Time 2 and reported to work. Features were not checked one by one, and the
published files, rebuilt by GitHub, have not been installed on a watch. Not
confirmed on a watch:

- the charge limit on a real charger;
- the compass, dictation with a real microphone and vibration strength;
- the fixes for screen, speaker, buttons, motor, sensor, Bluetooth and battery
  errors;
- skipping an alarm and heart rate in workouts;
- Privacy Lock with calls, alarms and Auto-Lock;
- blood oxygen with a real reading, which has never been seen;
- any effect or saving of *Watchface Saver*;
- installing and using the Italian pack from the phone;
- the start-up logo on a real start;
- battery life: no saving has been measured;
- updating by opening the file from the phone, and going back to the official
  firmware.

Automated tests: 699 of 699 passed on the computer at `53195dd10`, the code of
the build tried on the watch. For the release, GitHub ran the unit tests, built
both firmware slots and the Italian pack, and published the files.

## Install

1. First download the official file, so that you can go back:
   `normal_obelix_pvt_v4.48.3.pbz` from the
   [PebbleOS releases](https://github.com/coredevices/PebbleOS/releases).
2. Download `VibbleOS-1.0.0-time2.pbz` from the
   [VibbleOS 1.0.0 release](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0).
3. Update the Pebble app (2.0 or newer) and charge the watch and the phone.
4. In the Pebble app turn on *Settings > Show debug options*, then in *Devices*
   tap your watch, *Firmware Update Debug > Sideload FW*, and choose the VibbleOS
   file.
5. Keep the watch close until it restarts, then check the version in *Settings >
   System > Information*.

The app may offer the official firmware again. Do not accept it if you want to
keep VibbleOS: leave automatic firmware updates off and turn on *Disable FW
update notifications* in the watch settings of the app.

**Italian, optional:** open `VibbleOS-1.0.0-italiano.pbl` with the Pebble app,
then choose it on the watch in *Settings > Display > Language*. To go back,
choose *English*. *System > Information* shows the language as `it_CH`: this is
on purpose, so that the app does not replace the pack with another Italian one.

Full steps:
[install guide](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/install.md).

## Go back to the official firmware

Follow the same install steps and choose the official file. If after the restart
the watch still shows VibbleOS, or if it does not start, follow the
[recovery steps](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/install.md#if-the-watch-does-not-start).
None of this has been tried on a watch.

## In breve, in italiano

**Versione di prova, solo per Pebble Time 2.** Un firmware difettoso può lasciare
l'orologio inutilizzabile: installalo solo se puoi farne a meno per un po'.

- **Novità:** salti solo la prossima sveglia; sveglia graduale; limite di carica
  all'80% o 90% (spento di serie); blocco tasti; meno tocchi accidentali; tema
  scuro dal tramonto all'alba; pacchetto italiano facoltativo; nuovo logo di
  avvio; numero di versione proprio, `VibbleOS 1.0.0`; varie correzioni, anche a
  schermo, motore, sensori, retroilluminazione, tocco, Bluetooth e batteria.
- **Altoparlante:** un suono partito a volume zero si sente se alzi il volume
  mentre suona.
- **Piccoli risparmi, non misurati:** il Bluetooth veloce dopo il collegamento
  dura 10 secondi invece di 30 e si saltano alcune scritture inutili.
- **Blocco privacy** (spento di serie, in *Impostazioni > Sistema > Blocco
  tasti*): a orologio bloccato le notifiche non compaiono. **Non è sicurezza:**
  non c'è un PIN, il riavvio sblocca, chiamate e sveglie compaiono.
- **Scuoti per chiudere** (spento di serie, in *Impostazioni > Notifiche*): due
  scosse del polso chiudono la notifica.
- **Limite noto:** il giro del polso che accende lo schermo può chiudere anche la
  notifica. Se succede, lascia spento *Scuoti per chiudere*.
- **Ossigeno:** l'app Salute mostra l'ultima lettura in una scheda propria. La
  scheda c'è solo con *SpO2* acceso (*Impostazioni > Salute*, dopo *Monitora
  salute*), spento di serie. Una lettura vera non è mai stata vista.
- **Risparmio quadrante** (spento di serie): predisposizione per sviluppatori.
  Non si conosce un quadrante compatibile: oggi non cambia nulla e non è stato
  misurato alcun risparmio.
- **Cambia per te:** nell'allenamento avviato a mano il battito si misura solo se
  in *Impostazioni > Salute* attivi *Monitora salute* e poi *FC ❤ durante
  attività* (senza il pacchetto italiano: *Settings > Health > Health Tracking*
  e *HR During Activity*).
- **Provata:** prima del rilascio, una compilazione dello stesso codice è stata
  installata su un Time 2 e funziona; le funzioni non sono state controllate una
  per una. I file pubblicati, ricompilati da GitHub, non sono stati messi su un
  orologio. Il ritorno al firmware ufficiale non è stato provato.
- **Aggiornare:** a mano. Scarichi il `.pbz` della nuova versione e lo apri con
  l'app Pebble: l'orologio non si aggiorna da solo.
- **Installare:** scarica prima il file ufficiale 4.48.3, poi quello di
  [VibbleOS 1.0.0](https://github.com/Syax89/VibbleOS/releases/tag/v5.0.0-vibble1.0.0). Nell'app Pebble usa *Sideload FW*
  ([guida](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/install.md),
  in inglese).
- **Tornare indietro:** stessi passi, con il file ufficiale. Se dopo il riavvio
  vedi ancora VibbleOS, entra nel recupero a mano e installa il file ufficiale
  ([passi](https://github.com/Syax89/VibbleOS/blob/main/docs/vibbleos/install.md#if-the-watch-does-not-start)).
- **Aggiornamento ufficiale:** non accettarlo, se l'app lo propone e vuoi
  restare su VibbleOS.
