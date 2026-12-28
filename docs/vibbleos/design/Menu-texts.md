# Menu texts: what a wearer cannot work out

A review of every menu and screen on 26 December 2026, asking whether somebody
who sees only the watch can tell what each entry means. It was done on the code
and the Italian language file at `8984795f1`: **nothing was looked at in the
emulator or on a wrist**, so real lengths and layout are not checked. Each row
says whether the problem was *seen* in those files or *inferred*.

The last column compares each proposal with the Italian texts that the change
`testi: nomi e voci chiare in inglese e italiano` adds or edits. It is an
automatic exact match: **yes** all the proposed strings are there, **partly**
some are there or were worded differently, **no** none was found among the
edited texts (it may be worded differently, or left as it was). Check the
screen before relying on a row.

Names chosen by the user for the whole system: Oxygen (*Ossigeno*),
*Battito*, *Sì/No* in switches, *Quadranti*, *Linea tempo*, *Elenco app* and
one name, *Non disturbare*.

## Settings: Bluetooth, notifications, sound, Quiet Time

| Screen | Now (EN → IT) | Problem | Proposed EN | Proposed IT | Done |
| --- | --- | --- | --- | --- | --- |
| All settings | On / Off → On / Off | Switch values stay in English (seen) | On / Off | Sì / No | yes |
| Bluetooth | Connection → Connessione; Airplane Mode → Modalità aereo | The first row toggles airplane mode; the title does not say so (inferred) | Airplane mode / Off · phone name / On | Modalità aereo / No · nome telefono / Sì | yes |
| Bluetooth | Forget → Dimentica; You're all set → Terminato | Unpairs at once without asking (seen); vague words (inferred) | Unpair phone / Done | Dissocia telefono / Fatto | partly |
| Bluetooth > phone | Connected → Connesso, only while connected | Empty when disconnected on round screens (seen) | Connected / Not connected | Collegato / Non collegato | yes |
| Notifications | Filter → Filtro | Does not say what is filtered (inferred) | Alerts: All / Calls only / None | Avvisi: Tutte / Solo chiamate / Nessuna | yes |
| Notifications | Notification Duration; None, 15 sec, 30 Secondi, 3 Minuti | Mixed units and capitals (seen); None means until closed (inferred) | Until closed; 15 s / 30 s / 1 min / 3 min / 10 min | Fino a chiusura; 15 s / 30 s / 1 min / 3 min / 10 min | yes |
| Notifications | Vibe Timing → Quando vibra; Inizio / Fine | Start and end of what? (inferred) | At start / At end | All'inizio / Alla fine | yes |
| Notifications | Group by Sender → Per mittente; Mai / 1 giorno / 1 settimana / Tutte | No verb; odd feminine form (inferred) | Group by sender; Never / 24 hours / 7 days / Always | Raggruppa mittenti; Mai / 24 ore / 7 giorni / Sempre | yes |
| Notifications | Clock & Music; Big & Bold and Bigger & Bolder → both Grande e grassetto | Two options share one translation, Default in English (seen) | Text style: Default / Bold / Big / Bigger / Huge | Stile testo: Predefinito / Grassetto / Grande / Più grande / Enorme | yes |
| Notifications | Same as System → Come nel sistema | Which system setting? (inferred) | Same as display | Come lo schermo | yes |
| Sounds & Vibration | Mute Speaker → Silenzia audio; Volume | Double negative; volume of what? (inferred) | Speaker muted; Speaker volume | Altoparlante muto; Volume audio | yes |
| Sounds & Vibration | Notifications, On Disconnect, System, Disabled, Standard - Basso | Look like other menus; long values (inferred) | Notification pulse; Phone disconnect; Vibration strength; None / Low / Medium / High | Vibra notifiche; Se si scollega; Forza vibrazioni; Nessuna / Basso / Medio / Alto | yes |
| Quiet Time | Manual → Manuale | Reads as a mode, not as silence now (inferred) | Silence now | Silenzio ora | yes |
| Quiet Time | Calendar Aware → Con calendario; Interruptions → Interruzioni | Opposite-sounding commands (inferred) | Calendar events; Exceptions: Silence all / Calls only | Da calendario; Eccezioni: Silenzia tutto / Solo chiamate | yes |
| Quiet Time | Notifications; Off / On - Si chiude / On - Resta | Same name as the Notifications menu (inferred) | Notifications; Off / On · Closes by itself / On · You close it | Notifiche; No / Sì · Si chiude da sola / Sì · Chiudi tu | yes |
| Quiet Time > light | Motion, Notifications, Disable | Do not say that they turn the light on (inferred) | On movement; On notification; Disable | Al movimento; Alla notifica; Disattiva | yes |

## Settings: buttons, gestures, lock, display

| Screen | Now (EN → IT) | Problem | Proposed EN | Proposed IT | Done |
| --- | --- | --- | --- | --- | --- |
| Buttons & Gestures | Touch → Tocco; Touch Navigation → Menu al tocco; Tocco spento | Does not say touchscreen; does more than it says (inferred) | Touchscreen; Touch gestures; Turn touch on first | Schermo tattile; Gesti al tocco; Prima attiva Tocco | yes |
| Buttons & Gestures | Motion Sensitivity → Sensibilità movimento | Does not say it is about the shake (inferred) | Shake sensitivity | Sensibilità scossa | yes |
| Quick Actions | Hold on the watchface → Premuto sul quadrante | Sounds like a button (inferred) | Long touch | Tocco lungo | yes |
| Quick Actions | Tap Up/Down → Premi su/giù; Hold → Premuto su/centro/giù | Premuto alone does not say long press (inferred) | Tap Up/Down; Hold Up/Center/Down/Back | Premi breve su/giù; Tieni premuto Su/Giù/Centro/Indietro | partly |
| Quick Actions | Unassigned → Non assegnato; Apps → App.; Menu app | Two labels for one state; Menu app untranslated (seen) | None; Apps; App list | Nessuna; App; Elenco app | yes |
| Quick Actions list | Toggle Backlight, Toggle Motion Backlight, Toggle Quiet Time, … | Up to 41 characters, cut on round screens (seen) | Backlight on/off; Wake on motion; Quiet time on/off; Auto-lock on/off; Lock now; Clear history | Retroill. ON/OFF; Luce al movimento; Non disturbare ON/OFF; Blocco auto ON/OFF; Blocca ora; Svuota cronologia | partly |
| Quick Actions, first use | Open favorite apps quickly with a long button press … | Watchface untranslated; which press? (seen, inferred) | Open favorite apps with a long press on the watch face or a button. | Apri le app preferite tenendo premuto il quadrante o un tasto. | yes |
| Button Lock | Button Lock, subtitle 1 secondo | Reads as how long it locks (inferred) | Button lock; Unlock: hold 1 s | Blocco tasti; Sblocca: tieni 1 s | no |
| Button Lock | Hold Duration; Lock Combo; Set a combo first | Which press? Combo reads as a code (inferred) | Hold to unlock; Unlock combo; Set unlock first | Pressione sblocco; Combinazione sblocco; Prima imposta sblocco | yes |
| Button Lock | Privacy Lock → Blocco privacy; Auto-Lock → Blocco auto | Does not say what is hidden; auto reads as car (inferred) | Hide notifications; Auto-lock | Nascondi notifiche; Blocco automatico | yes |
| Button Lock | Applies To → Applica a; Not While Charging → Escludi in carica | No object, vague values (inferred) | Auto-lock when; General use / Workout / Always; Not while charging | Blocco quando; Uso normale / Allenamento / Sempre; Non in carica | partly |
| Display | Light Mode → Modalità luce; Light & Wake → Luce e risveglio | Reads as a switch; risveglio reads as alarm (inferred) | Light preset; Light settings | Profilo luce; Impostazioni luce | yes |
| Display > light | Dynamic Backlight → Retroill. dinamica; Ambient Sensor; On (120) | Abbreviation, number without unit (seen) | Auto brightness; Bright / Standard / Dim; Light sensor; On · 120 lux | Luce automatica; Luminosa / Standard / Tenue; Sensore luce; Sì · 120 lux | yes |
| Display > light | Wake on touch → Attiva al tocco; Light Off Timeout → Spegnimento luce | Two names for one idea; timeout reads as a switch (inferred) | Light on touch; Double tap / Tap / Off; Light duration | Luce al tocco; Doppio tocco / Tocco / No; Durata luce | yes |
| Display | Watchface Saver → Risparmio quadrante; Non compatibile | Reads as if the saver were incompatible (inferred) | Watchface saver; No compatible watchface | Risparmio quadrante; Nessun quadrante adatto | partly |
| Display | Legacy Apps → Compatibilità app; Scalato (vicino) | vicino mistranslates Nearest (seen); technical words (inferred) | Legacy apps; Centered / Scaled (sharp) / Scaled (smooth); Show legacy apps | Compatibilità app; Centrato / Scalato (nitido) / Scalato (morbido); Mostra app vecchie | yes |
| Display | Dark Mode → Modalità scura; Programma; Orario programmato | Generic words (inferred) | Set times; Time range | Orari scelti; Fascia oraria | partly |
| Display | Accent Color → Colore tema; Default; Light Blue; Periwinkle | Missing from the Italian pack (seen) | Accent colour; Default / Light blue / Periwinkle | Colore accento; Predefinito / Azzurro / Pervinca | yes |
| Display > light colour | Change at Night; Transition; Sun: No Location; Night Hours | Do not say what changes or what is missing (inferred) | Use night colour; Colour change; Needs location; Night start-end | Usa colore notte; Passaggio colore; Serve posizione; Inizio-fine notte | yes |

## Settings: health, timeline, time, battery, system

| Screen | Now (EN → IT) | Problem | Proposed EN | Proposed IT | Done |
| --- | --- | --- | --- | --- | --- |
| Health | Health Tracking → Monitora salute; Turn on Health Tracking to use these items | Reads as a command; tap explains nothing (inferred) | Health tracking; Needs health tracking | Monitoraggio salute; Richiede Monitoraggio | partly |
| Health | HR Monitoring → Monitoraggio FC; Disabilitato; FC in allenamento; Off | FC is jargon; Disabilitato sounds broken (inferred) | Heart rate checks; 5 min / 10 min / 30 min / 1 hour / Never; Active heart rate; Off · pulse hidden | Controlli battito; 5 min / 10 min / 30 min / 1 ora / Mai; Battito in attività; No · battito nascosto | partly |
| Health | SpO2; SpO2 Monitoring → Monitoraggio SpO2; Disabilitato | Unexplained medical term (inferred) | Oxygen; Oxygen checks; Never | Ossigeno; Controlli ossigeno; Mai | partly |
| Health | Insights Style → Stile analisi; Standard / Giocoso | Changes the tone, not the analysis (inferred) | Advice tone; Plain / Playful | Tono consigli; Sobrio / Giocoso | yes |
| Health | Sleep Algorithm → Algoritmo sonno; Kraepelin / van Hees | Scientific names with no explanation (inferred) | Sleep detection; Movement / Wrist still | Rileva sonno; Movimento / Polso fermo | yes |
| Timeline | Quick View → Anteprima; Mostra sulla watchface prima di un evento. | Watchface untranslated (seen); imprecise (inferred) | Event preview; Shows the event on the watch face just before it starts. | Anteprima eventi; Mostra l'evento sul quadrante prima che inizi. | yes |
| Timeline | Unsupported Faces; Timing → Tempistica; Start Time → Ora inizio | 23 characters plus English; vague (seen, inferred) | No preview; Overlay / Shift up / Squish up; Notify before; At start | Senza anteprima; Sovrapponi / Sposta su / Comprimi su; Quanto prima; All'inizio | yes |
| Date & Time | Time Source → Origine orario; Timezone Source → Fonte fuso orario | Automatic does not say from the phone; two words (inferred) | Time from; Phone / Manual; Zone from; Pick area / Pick city | Ora da; Telefono / Manuale; Fuso da; Scegli area / Scegli città | partly |
| Battery | Charge Limit; Off | Off reads as charging disabled (inferred) | Charge limit; No limit | Limite di carica; Nessun limite | yes |
| Battery | Stand-By Mode → Risparmio in sosta; On · ferma FC/SpO2 | sosta is ambiguous; English and jargon (seen, inferred) | Still mode; On · pauses sensors | Risparmio da fermo; Sì · sensori in pausa | yes |
| System > Information | Recovery → Ripristina | Mistranslation: it is the recovery version (seen) | Recovery version | Versione recupero | yes |
| System > Information | BT Address, Bootloader, Serial, Uptime, Language it_IT, Legal | Technical words, English units, Legal looks like a link (seen) | Bluetooth ID; Startup version; Serial; On for; Legal: Open on phone | ID Bluetooth; Versione avvio; Numero seriale; Attivo da; Note legali: Apri sul telefono | partly |
| System > Certifications | DC Input, Milliampere-hour, Watt-hour, fixed English values | English values, electrical jargon (seen, inferred) | Power input; Battery capacity; Battery energy | Alimentazione; Capacità batteria; Energia batteria | yes |
| System > Debug | CoreDump now, ALS Threshold, Compact Settings DBs, … | Developer jargon reachable by anyone (seen) | Developer; Report and reboot; Light threshold; Compact storage | Sviluppatore; Report e riavvio; Soglia luce; Compatta archivio | yes |
| System > Reset | Factory Reset; Eseguire il ripristino? | Ripristino sounds like a repair, not like erasing (inferred) | Factory reset; Erase all data?; Erasing... | Reset di fabbrica; Cancellare tutti i dati?; Cancellazione... | yes |

## Apps and screens

| Screen | Now (EN → IT) | Problem | Proposed EN | Proposed IT | Done |
| --- | --- | --- | --- | --- | --- |
| App menu, watchfaces | Watchfaces; Timeline → Cronologia | Untranslated; confused with notification history | Watchfaces; Timeline | Quadranti; Linea tempo | yes |
| Notification list | Clear All → Cancella tutto; [Empty] | Untranslated (seen); sounds like erasing data (inferred) | Clear history; [No text] | Svuota cronologia; [Senza testo] | yes |
| Notification actions | Dismiss → Ignora; Dismiss All; Avvia silenzioso | Does not say that the phone is affected (inferred) | Dismiss on phone; Dismiss all; Start/End Quiet Time | Togli dal telefono; Togli tutte; Avvia/Fine Non disturbare | yes |
| Health > heart rate | TIME IN ZONES → ORA NEI FUSI; TODAY'S RANGE | Mistranslated as time zones (seen) | Time in zones; Today's range | Tempo in zona; Min-max di oggi | yes |
| Health > sleep | DEEP; Start / End; Tracking off; No data | English left in, two translations of No data (seen) | Deep sleep; Asleep / Awake; Tracking off; No data | Profondo; A dormire / Al risveglio; Monitoraggio spento; Nessun dato | yes |
| Health > measure | Measure HR now, Measure now, SpO2 off | Two names for one action (inferred) | Measure HR; Measure oxygen; Oxygen off; Oxygen checks | Misura battito; Misura ossigeno; Ossigeno spento; Controlli ossigeno | yes |
| Workout | TIME IN ZONE → ORA DEL FUSO ORARIO; BATTITO FC; Fine allenamento? | Mistranslation (seen); ambiguous question (inferred) | Time in zone; Heart rate; Waiting for HR; End workout? | Tempo in zona; Battito; Attesa battito; Terminare? | yes |
| Alarms | Snooze Delay → Posticipa; Skipped once → Salto attivo; Smart / Basic | Reads as an action; vague names (inferred) | Snooze delay; Next skipped; Gentle wake; Smart / Basic alarm | Ritardo posticipo; Prossima saltata; Avvio dolce; Sveglia intelligente / Sveglia normale | partly |
| Music | AVVIA RIPRODUZIONE SUL TELEFONO | May be cut on round screens (inferred) | START MUSIC ON PHONE | AVVIA MUSICA SUL TELEFONO | yes |
| Weather | Golden hr → Ora dor.; Feels like | Abbreviation; punctuation differs (seen, inferred) | Golden hour; Feels like -- / %d° | Ora dorata; Percepita -- / %d° | partly |

## Open choices

- Rows that do nothing while a feature is off (health, touch, lock without a
  combination): a short subtitle and, on tap, a notice with the way to turn it
  on.
- *Debug* is for developers: name it *Developer*, warn at every entry and ask
  before the actions that stop something.
- Titles were kept to about 16 to 18 characters and subtitles to 22. The longer
  forms need a try on screen at both text sizes.
- Holding a finger or Select on an app does not uninstall it, and the watch has
  no uninstall screen: apps are removed from the phone. Recommendation of the
  review: keep it that way.
