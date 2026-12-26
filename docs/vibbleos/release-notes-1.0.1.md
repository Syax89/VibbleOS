---
orphan: true
---

# VibbleOS 1.0.1: draft notes

**Not released yet.** There is no 1.0.1 tag and no file to download. This draft
describes the code on `main` on 26 December 2026 and changes until the release.
The latest release is [1.0.0](release-notes.md).

**Experimental firmware, for the Pebble Time 2 only.** A bad firmware can leave a
watch unable to start. Install it only if you can do without the watch for a
while.

*[Versione breve in italiano](#in-breve-in-italiano)*

## New since 1.0.0

- **Hold on the watchface** to open the app menu, on by default.
- **Blood oxygen:** a detail screen with today's chart, and *Measure now* for one
  reading on request, up to two minutes, with a warning when the reading is
  uncertain.
- **Heart rate:** *Measure HR now* for one reading on request.
- **Sleep:** a *Last night* page. With heart rate monitoring on, the watch can
  also use it to check that it is on your wrist.
- **Light:** choose the backlight colour on the watch, with a night colour that
  can fade in; calls can light the screen separately from notifications.
- **Dictation lock:** press Up while it says *Listening* to keep recording
  through a pause, up to 15 seconds.

How to use each one is in the [guide](guide.md). The full list of changes is in
the [changelog](https://github.com/Syax89/VibbleOS/blob/main/CHANGELOG.md).

## Changes you will notice

- **Settings** are reorganised into eleven entries
  ([what moved](guide.md#menus-in-101)).
- **Dictation** waits 2.5 seconds of silence instead of 2, and a tap outside the
  two icons no longer stops it.
- **Calls** light the screen even if you had turned *Notification Light* off.
  Turn off *Call Backlight* too to keep it dark.
- **Health app:** opening it no longer keeps the heart sensor on.
- **Green light at night:** the watch may take a heart rate reading to check that
  it is worn, also in *Stand-By Mode*, unless *HR Monitoring* is disabled.
- **Watchface Saver** is disabled until a watchface supports it, and a choice
  left on from 1.0.0 is switched off.
- **Notices** for *Stand-By Mode* and sunset dark mode stay until you close them,
  and a new screen says when the charge limit pauses charging.
- **Pairing again:** if the phone has forgotten the watch, forget the phone on
  the watch too first ([steps](guide.md#pairing-again)).
- **Bug reports:** the watch log now includes blood oxygen values. Do not attach
  it to a public issue.

## Fixed

- The wrist movement that lights the screen no longer counts towards closing a
  notification with *Shake to Close*. Not tried on a wrist.
- Bluetooth security: nearby devices can no longer remove your pairing, block
  Bluetooth or pair without a prompt. The Bluetooth fixes of PebbleOS 4.48.4 are
  included.
- Sleep and steps were not counted with a watchface or app that reads motion
  often.
- Words are no longer lost when a notification covers a dictation.
- The watchface shows the new time at once after a time zone change.
- The last blood oxygen reading survives a restart.
- Many small driver fixes for rare error cases.
- Less repeated writing to flash, fewer file reads by activity tracking and
  fewer redraws in Health. No saving has been measured.
- Timed blood oxygen readings are no longer skipped with the wrist flat on a
  desk when the heart rate says the watch is worn. Not tried on a watch.
- Some cases where the watch stayed awake or woke up for nothing, after a
  microphone or Bluetooth error, on the charger or with a heart sensor that could
  not turn on. No saving has been measured.

## Known limits

- On the one Time 2 tried, *Measure now* for blood oxygen gave a reading only on
  the fourth attempt, and the cause is not known. The blood oxygen card once
  stayed on *Yesterday*.
- Most of what is new has not been checked on a watch
  ([feature list](features.md)). The [watch check](watch-check.md) is the page to
  try it with.
- Blood oxygen does not reach Apple Health or Health Connect: the Pebble phone
  app, in its public code of 22 December 2026, does not copy it there.
- Battery life: no saving has been measured.
- Start and response times are in [firmware timing](performance.md).

## Install, update and go back

The 1.0.1 files are not published. Once they are, follow
[updating a watch](releases.md#updating-a-watch), and
[install and go back](install.md) for the way to the official firmware.

## In breve, in italiano

**Bozza: la 1.0.1 non è ancora uscita.** Solo per Pebble Time 2, versione di
prova.

- **Novità:** tieni il dito sul quadrante per aprire il menu (acceso di serie);
  dettaglio dell'ossigeno con grafico di oggi e *Misura ora* (fino a due
  minuti, con avviso *Lettura incerta*); *Misura ora il
  battito*; pagina *Stanotte*; colore della luce scelto dall'orologio; luce
  delle chiamate separata; lucchetto della dettatura (**Su** mentre è
  *In ascolto*, al massimo 15 secondi).
- **Cambia per te:** impostazioni riordinate; la dettatura aspetta 2,5 secondi di
  silenzio; le chiamate accendono lo schermo anche se avevi spento la luce delle
  notifiche; di notte può accendersi la luce verde del sensore; nel registro
  dell'orologio ci sono anche i valori dell'ossigeno.
- **Corretti:** sicurezza Bluetooth; sonno e passi non contati con certi
  quadranti; dettatura persa quando arriva una notifica; ora dopo il cambio di
  fuso.
- **Ossigeno e telefono:** oggi l'app del telefono non lo scrive in Salute di
  iPhone né in Health Connect.
- **Limiti:** sull'unico Time 2 provato l'ossigeno è riuscito solo al quarto
  tentativo; quasi tutte le novità non sono ancora provate sull'orologio.
