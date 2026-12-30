---
orphan: true
---

# VibbleOS 1.0.1: draft notes

**Not released yet.** There is no 1.0.1 tag and no file to download. This draft
describes the code on `main` on 29 December 2026 and changes until the release.
The latest release is [1.0.0](release-notes.md).

**Experimental firmware, for the Pebble Time 2 only.** A bad firmware can leave a
watch unable to start. Install it only if you can do without the watch for a
while.

*[Versione breve in italiano](#in-breve-in-italiano)*

## New since 1.0.0

- **Hold on the watchface** to open the app menu, on by default. A small ring
  fills while you hold. It works once the screen is awake.
- **Notification strip:** on the watchface, a new phone message can show as a
  strip at the bottom instead of taking the whole screen
  (*Settings > Notifications > Watchface Strip*). Off by default, and not seen
  in the emulator or on a watch.
- **Blood oxygen:** a detail screen with today's chart, and *Measure oxygen* for
  one reading on request, up to two minutes, with a filling bar and, at the end,
  a warning when the reading is uncertain. The card is there also while oxygen
  is off, with a button to turn it on.
- **Heart rate:** *Measure HR* for one reading on request.
- **Sleep:** a *Last night* page. With heart rate monitoring on, the watch can
  also use it to check that it is on your wrist.
- **Light:** choose the backlight colour on the watch, with a night colour that
  can fade in; calls can light the screen separately from notifications.
- **Dictation lock:** press Up while it says *Listening* to keep recording
  through a pause, up to 15 seconds.
- **Motion light:** *Wake on motion* is now its own row in *Display*, on by
  default in every light preset. It stays off while you sleep and at night, and
  you can set the night hours.
- **Eight more workout types:** *Cycling*, *Strength*, *Swimming*, *Skiing*,
  *Pickleball*, *Tennis*, *Boxing* and *Rowing*, started by hand. The official
  Pebble phone app does not know them and does not record those workouts.

How to use each one is in the [guide](guide.md). The full list of changes is in
the [changelog](https://github.com/Syax89/VibbleOS/blob/main/CHANGELOG.md).

## Changes you will notice

- **Italian** is built into the Time 2 firmware: choose *Italiano* in
  *Settings > Display > Language*, with no language file to load, and new texts
  arrive with each update. Watches already in Italian stay in Italian.
- **Settings** are reorganised: everyday entries first, with *Quick Actions*
  on the first page ([what moved](guide.md#menus-in-101)).
- **Names** are plainer in English and Italian: *Oxygen* instead of SpO2,
  *Battito* instead of FC, *Sì/No* in switches, *Quadranti*, *Linea tempo*,
  *Elenco app*, one name *Non disturbare*; notification actions say when they
  act on the phone.
- **At night**, from 22:00 to 07:00, moving the wrist no longer lights the
  screen; buttons and touch still do. Turn off *Night off* in *Settings >
  Display > Wake on motion* to get it back.
- **Max Brightness** now follows the room light too.
- **Motion light** has one name, *Wake on motion* (*Luce al movimento*), also
  in Quick Actions, where it now asks before switching and says when the light
  is blocked. With *Backlight* off, its row in *Display* adds *light off* while it is on.
- ***Quiet Time > Notifications*** says who closes the notification:
  *On · Closes by itself* or *On · You close it*.
- ***Quiet Time > Silence now*** reads *On* also when a schedule or a calendar
  event started Quiet Time, and switches what is in effect.
- **Turning oxygen on** shows a short notice: a reading can take up to two
  minutes.
- **Information** (*Settings > System*) says whether the experimental options
  are on.
- **Daily step alert:** if you are walking at the usual time, the pop-up waits
  for five minutes below 40 steps a minute; the Timeline entry keeps its time
  ([how it works](guide.md#daily-step-summary)). The pop-up needs activity
  alerts, off unless turned on in the phone app. Not tried on a watch.
- **Health off:** the Health and Workout apps say where to turn it on, and the
  greyed rows explain what to do when tapped.
- **Workout:** a right swipe goes back on the Timer and Choose Workout screens.
- **Dictation** waits 2.5 seconds of silence instead of 2, and a tap outside the
  two icons no longer stops it.
- **Calls** light the screen even if you had turned *Notification Light* off.
  Turn off *Call Backlight* too to keep it dark.
- **Health app:** opening it no longer keeps the heart sensor on.
- **Green light at night:** the watch may take a heart rate reading to check that
  it is worn, also in *Still mode*, unless *Heart rate checks* is *Never*.
- **Watchface Saver** is disabled until a watchface supports it, and a choice
  left on from 1.0.0 is switched off.
- **Notices** for *Still mode* and sunset dark mode stay until you close them,
  and a new screen says when the charge limit pauses charging.
- **Pairing again:** if the phone has forgotten the watch, forget the phone on
  the watch too first ([steps](guide.md#pairing-again)).
- **Bug reports:** the watch log now includes blood oxygen values. Do not attach
  it to a public issue.

## Fixed

- A quick flick no longer makes a menu shoot far past the finger. Seen in the
  emulator only.
- The Weather warning without a location answers to touch. Seen in the emulator
  only.
- The day's sleep and deep sleep totals no longer include daytime naps, so they
  match the day bar and *Last night*.
- While the light cannot come on (*Backlight* off, night hours, sleep or Quiet
  Time), wrist movements no longer wake the watch for it. Not tried on a watch;
  no saving has been measured.
- On the watchface, the ring of a held finger sits above the notification strip
  instead of covering it.
- The wrist movement that lights the screen no longer counts towards closing a
  notification with *Shake to Close*. Not tried on a wrist.
- Bluetooth security: nearby devices can no longer remove your pairing, block
  Bluetooth or pair without a prompt. The Bluetooth fixes of PebbleOS 4.48.4 are
  included.
- Timed blood oxygen readings now wait up to two minutes instead of giving up
  after 45 seconds.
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

- Health detail pages: dragging scrolls them, and a tap outside the button no
  longer starts its action. Not tried on a watch.
- In a paused workout, a finger resting on the side icons no longer resumes it.
  Not tried on a watch.
- The *Airplane mode* Quick Action sets the state it asks about, instead of
  inverting the one in force. Not tried on a watch.

## Known limits

- On the one Time 2 tried, *Measure oxygen* gave a reading only on the fourth
  attempt, and the cause is not known. The blood oxygen card once
  stayed on *Yesterday*.
- Most of what is new has not been checked on a watch
  ([feature list](features.md)). The [watch check](watch-check.md) is the page to
  try it with.
- Blood oxygen does not reach Apple Health or Health Connect: the Pebble phone
  app, in its public code of 22 December 2026, does not copy it there.
- The official Pebble phone app does not record workouts of the eight new types;
  they stay visible on the watch.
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
  anello che si riempie mentre tieni;
  striscia delle notifiche sul quadrante (*Striscia sul quadrante*, spenta di
  serie, mai vista sull'orologio); dettaglio dell'ossigeno con grafico di
  oggi e *Misura ossigeno* (fino a due minuti, con barra di avanzamento e
  avviso *Lettura incerta* alla fine); *Misura
  battito*; pagina *Stanotte*; colore della luce scelto dall'orologio; luce
  delle chiamate separata; lucchetto della dettatura (**Su** mentre è
  *In ascolto*, al massimo 15 secondi); *Luce al movimento* con una riga sua in
  *Display*, accesa di serie; otto nuovi allenamenti (*Ciclismo*, *Forza*,
  *Nuoto*, *Sci*, *Pickleball*, *Tennis*, *Boxe*, *Canottaggio*).
- **Cambia per te:** l'italiano è integrato nel firmware del Time 2: si sceglie
  da *Impostazioni > Display > Lingua* senza caricare file, e le frasi nuove
  arrivano con ogni aggiornamento (chi era già in italiano resta in italiano);
  dalle 22 alle 7, e mentre dormi, muovere il polso non
  accende lo schermo (l'orario di notte si spegne da *Non di notte*);
  impostazioni riordinate; la dettatura aspetta 2,5 secondi di
  silenzio; le chiamate accendono lo schermo anche se avevi spento la luce delle
  notifiche; nomi più chiari (*Ossigeno*, *Battito*, *Sì/No*, *Quadranti*,
  *Linea tempo*); in Allenamento lo scorrimento a destra torna indietro;
  di notte può accendersi la luce verde del sensore; nel registro
  dell'orologio ci sono anche i valori dell'ossigeno; l'avviso giornaliero dei
  passi, se stai camminando, aspetta 5 minuti sotto i 40 passi al minuto (la
  voce in *Linea tempo* resta alla solita ora; l'avviso richiede quelli di
  attività, accesi dall'app del telefono; non provato sull'orologio).
- **Più chiaro:** *Luce al movimento* ha lo stesso nome nelle azioni rapide,
  chiede conferma e dice perché la luce è bloccata; in *Non disturbare >
  Notifiche* si legge chi chiude la notifica; accendendo l'ossigeno un avviso
  dice che una lettura può richiedere fino a 2 minuti; *Silenzio ora* segna
  *Sì* anche quando *Non disturbare* è partito da un orario o dal calendario.
- **Corretti:** scorrimento e tocchi nei dettagli di Salute; allenamento in pausa che ripartiva con il dito fermo; pisolini tolti dal totale del sonno; scorrimento dei menu troppo veloce; sicurezza Bluetooth; sonno
  e passi non contati con certi quadranti; dettatura persa quando arriva una notifica; ora dopo il cambio di
  fuso.
- **Ossigeno e telefono:** oggi l'app del telefono non lo scrive in Salute di
  iPhone né in Health Connect.
- **Allenamenti e telefono:** l'app ufficiale non conosce gli otto nuovi tipi
  e non li registra; restano sull'orologio.
- **Limiti:** sull'unico Time 2 provato l'ossigeno è riuscito solo al quarto
  tentativo; quasi tutte le novità non sono ancora provate sull'orologio.
