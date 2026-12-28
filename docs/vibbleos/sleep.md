# Sleep tracking

How the watch decides that you are asleep, how that compares with published
methods, and what could be done better. Written from the code on `main`
(commit `657b0a8ce`, 25 December 2026). **Nothing on this page was measured on a
watch**; the heart-rate worn proof was simulated on public sleep recordings, not
tried on a wrist.

## In short

- The watch decides **only from movement and the angle of the wrist**. Heart
  rate only tells that the watch is on or off your wrist: it does not decide
  when you fall asleep or wake.
- The default method is [van Hees 2015](#references): you are asleep when the
  wrist has not changed angle by more than 5 degrees for 5 minutes.
- "Deep" sleep is **long stillness**, not a sleep stage measured from your
  body. There is no REM.
- Lying awake and very still can count as sleep. A nap much shorter than an
  hour is not recorded, unless the experimental [short-nap option](#short-naps-with-heart-rate)
  is built in: then about 20 minutes with heart-rate evidence can count.
- The default method was tried by its author for a few nights on this model,
  against another wrist tracker. It has never been checked against a sleep lab
  on this watch; see the [computer simulation](#heart-sensor-at-night) on
  recordings from another one.

## What you see on the watch

- **Health, Sleep card**: the last night with its start and end, a chart of
  *Awake*, *Light* and *Deep*, the deep sleep time and the 30 day average.
  *Light* means "asleep, not deep".
- A morning sleep summary, and a timeline entry for naps.
- The day's sleep total and deep sleep time leave naps out, as the day bar and
  *Last night* do. Naps are still recorded.
- The data also goes to the phone app.
- **Settings > Health > Health tracking** turns it on. The method can be changed
  in *Settings > Health > Sleep detection*, where *Wrist still* is van Hees and
  *Movement* is Kraepelin (in 1.0.0, *Sleep Algorithm* under *System >
  Debugging*).

## How it works

1. **Movement.** The accelerometer is read 25 times a second. Each minute gets
   an activity count (VMC, how much the watch moved) and an average
   orientation.
2. **Asleep or awake, minute by minute.** One of two methods:
   - **van Hees** (default, `lib/vanhees`): every 5 seconds it takes the
     median angle of the wrist. A minute is asleep if it lies in at least
     5 minutes with no change above 5 degrees. Movement that does not turn the
     wrist is ignored.
   - **Kraepelin** (`lib/kraepelin`): a weighted sum of the activity counts of
     the minutes around it must stay below a threshold.
3. **Not worn.** A minute does not count if the watch is charging or the heart
   sensor recently said it is off the wrist. Long runs with the same
   orientation, or with the watch lying flat, can also discard a session,
   unless a recent good heart-rate reading proves the watch is worn.
4. **Sessions.** The same rules build sleep periods for both methods.
5. **Deep.** A second pass marks long stretches with almost no movement. It
   always uses the activity counts, also with van Hees.
6. **Naps.** A period that starts and ends between 12:00 and 21:00 and lasts
   3 hours or less is shown as a nap. A sleep "day" ends at 21:00. The
   experimental short-nap option can keep a daytime nap of about 20 minutes
   when heart-rate evidence covers it (see below).

The verdict for a minute is known 4 to 5 minutes later, because both methods
look at what comes after it.

### The numbers

| Rule | Value |
| --- | --- |
| Sleep starts after | 5 asleep minutes in a row |
| Sleep ends after | 11 awake minutes in a row (14 in the first hour) |
| Shortest period kept | 60 minutes, counting the awake minutes that close it, so about 50 minutes of sleep |
| Kraepelin asleep threshold | weighted count at most 330 |
| Kraepelin only: period dropped when | average count above 180, or more than 89% of minutes show movement |
| Deep starts after | 20 minutes with weighted count at most 160 |
| Not worn: long run | 150 minutes or more overlapping the period, or a run covering it almost end to end |
| Not worn: heart sensor | off-wrist reading in the last 15 minutes |
| Worn proof from heart sensor | On-wrist reading with high confidence (80 or more) for 75 minutes, unless strong movement or an off-wrist reading clears it |
| Automatic worn check | After 20 minutes of doubtful stillness in a forming sleep period; at least 30 minutes apart; pauses after 3 without a good reading, until strong movement |

The not-worn rules in full are under *Not worn* on the
[Kraepelin](../libraries/kraepelin.md) page.

### Heart sensor at night

With heart rate monitoring on (the default), the watch measures every 10
minutes for at most 60 seconds, so these timed readings keep the green light
on for 10% of the time at most. The readings are stored. A valid on-wrist
reading with high confidence, from these timed measurements or from the check
below, also proves the watch is worn, so a very still sleeper is not discarded
as if the watch were on a table. Readings started by hand, for a workout or by
another app do not. The proof lasts up
to 75 minutes, the longest heart-rate interval plus the off-wrist margin, and
strong movement or an off-wrist reading clears it. Sleep start and end are
still decided by movement alone.

**Automatic worn check.** When a forming sleep period has looked still and
possibly off the wrist for 20 minutes, with no proof that the watch is worn, the
watch opens one heart rate window on its own, outside the chosen interval:

- also during *Still mode*; other users of the sensor stay paused;
- the green light is on for at most 60 seconds: the window closes at the first
  good reading, or after 40 seconds without a valid sample;
- checks are at least 30 minutes apart, and after three without a good reading
  the watch waits for strong movement;
- not while charging, with *Heart rate checks* set to *Never*, or right after
  the sensor reported the watch off the wrist;
- its readings are stored like the others and show in the *Health* heart rate
  chart.

While the timed readings keep proving the watch is worn, the check does not
run.

There is nothing new to turn on: *Health tracking* must be on and *Heart rate
checks* not set to *Never*, and without readings nothing changes.

Blood oxygen is off by default and is not used for sleep: research for this
change found no evidence that it helps tell sleep from wake, and its readings
have no off-wrist signal.

**Simulated, not worn.** The watch code was run on a computer on the 31 public
[Walch recordings](#references), which come from another watch and have a sleep
study to compare with. Heart rate readings were simulated every 10, 30 or 60
minutes, from every possible starting minute: 3100 runs. The automatic worn
check is **not** part of these numbers. With the default van Hees method,
averages over the 31 nights:

| Against the sleep study | Without readings | Every 10 min | Every 30 min | Every 60 min |
| --- | --- | --- | --- | --- |
| Total sleep error, either direction | 43 min | 27 min | 28 min | 29 min |
| Total sleep counted | 14 min less | 5 min more | 4 min more | 2 min more |
| Sleep recognised | 90.4% | 94.4% | 94.1% | 93.7% |
| Wake recognised | 34.3% | 30.4% | 30.9% | 31.3% |

Only two nights changed, and none ended with a larger total sleep error:

- one was recovered in every run: from 120 to 473 minutes of sleep, where the
  study found 466, although wake recognised on that night fell from 79% to 21%;
- the other was recovered only in part, and not every time: in 7 of 10 runs with
  readings every 10 minutes, 15 of 30 every 30 minutes and 23 of 60 every
  60 minutes. In the other runs it stayed lost.

So the proof mainly recovers missed sleep, at the price of **a little more time
awake counted as sleep**. With the Kraepelin method the average total sleep
error fell from 49 to 33 to 35 minutes, the total counted went from 2 to 18 to
21 minutes more than the study, and wake recognised fell from 23% to 19% (10
minute readings). The recordings have no naps and no time off the wrist.

**A very still night can still be lost.** *Still mode* (*Settings > Battery*,
on by default) stops the timed heart rate readings after about 30 minutes
without movement. The automatic check can renew the proof during the night, but
a proof still lasts at most 75 minutes from its reading, a good reading is not
guaranteed, and after three failed checks the watch waits for strong movement.
From reading the code; never tried on a wrist.

### Short naps with heart rate

**Experimental, off by default and in no release:**
`CONFIG_VIBBLE_NAP_HEART_RATE`, which needs `CONFIG_EXPERIMENTAL_FEATURES`. The
`prova27` and `prova28` trial packages have it on.
With the option off the watch behaves as before.

A sleep period can be kept at **30 minutes of sleep cycle** (about 20 minutes of
sleep, since the opening and closing awake minutes count) instead of 60, but only
when:

- every scored sleep minute is inside the 12:00-21:00 nap window;
- at least one scored sleep minute has heart-rate nap evidence: the watch is
  proven worn and that minute's heart-rate median is at least **5 beats below
  the user's resting heart rate** preference (default 70).

It reuses the readings and worn proof already taken by [heart sensor at
night](#heart-sensor-at-night): scheduled measurements and the automatic worn
check. With heart-rate monitoring off (*Heart rate checks* set to *Never*) there
is no proof and no reading, so no short nap is recorded and no sensor is turned
on. No extra measurement window or wake-up is added.

**Battery:** tests only; no extra sensor time is added. The cost is the same
existing heart-rate schedule plus a few comparisons per minute. Expected cost
is negligible; not measured.

**Limits:** heart rate does not prove sleep. Stillness on a sofa with a heart
rate at least 5 beats below resting can be counted as a nap; a watch off the
wrist, charging, without a worn proof, or with a heart rate above the threshold
is not. With a long heart-rate interval (30 or 60 minutes) a short nap can miss
a reading and be dropped. Not tried on a wrist.

## Finding out why a night is missing

The watch writes to its own log when the automatic check starts and ends, and
when a sleep period of about an hour or more is thrown away, with the reason. See
[Diary in the watch log](guide.md#diary-in-the-watch-log).
`tools/night_report.py` sums those lines up. What was recorded for the latest
night, with the battery at both ends, is on the
[Last night](guide.md#last-night) page of the watch.

## Limits we can read in the code

These follow from the rules above. None has been reproduced on a watch.

- **Still but awake.** Reading or watching a film in bed with a still wrist
  can start the night early. With van Hees there is no movement check to wake
  the session.
- **Short naps.** Under about 50 minutes of sleep, nothing is recorded, unless
  the experimental [short-nap option](#short-naps-with-heart-rate) is built in
  and heart-rate evidence covers it (then about 20 minutes can be recorded).
- **Watch left on a table.** With heart rate monitoring off, only movement can
  tell. A watch on a table can show as sleep while it lasts; the not-worn
  rules remove it later.
- **A very still sleeper or nap.** A minute counts as "possibly not worn" when
  the orientation is the same as the minute before (even with some small
  movement) or the watch lies flat. If that goes on for almost the whole
  period, the whole period is discarded.
- **Accuracy little tested.** The automatic tests of van Hees use made-up
  signals. The sleep recordings in the tests are old minute counts, which the
  default method cannot use. The worn proof has been simulated only on public
  recordings without naps or off-wrist periods, and not yet tried on a watch.
  The automatic worn check has automated tests only.

## The one test on this watch

From the upstream change that added van Hees (pull request 2874): four nights
and two naps on a Pebble Time 2, next to another wrist tracker, not a sleep
lab. Not repeated by VibbleOS.

| Compared with the tracker | van Hees | Kraepelin |
| --- | --- | --- |
| Start and end of sleep | within 6 minutes | within 3 minutes |
| Time asleep, night 1 | 6 minutes less | 1 minute more |
| Time asleep, night 2 (restless) | 30 minutes more | 1 h 59 min less |

Both started naps 30 to 40 minutes early, and van Hees did not see two short
awakenings.

## Compared with published methods

| Good practice | Here | Note |
| --- | :---: | --- |
| Arm angle to find rest (van Hees 2015) | ✓ | Default. The paper also uses a sleep diary to know when the night is; the watch looks around the clock |
| Find the night window without a diary (van Hees 2018) | — | Not implemented |
| Use the time of day as an input (Walch 2019) | — | It only labels naps |
| Minimum lengths to remove short flips (actigraphy rescoring, Palotti 2019) | ✓ | 5 minutes to start, 11 to wake |
| Heart sensor to tell that the watch is not worn | ✓ | Only with heart rate monitoring on |
| Heart rate to score sleep or stages (Walch 2019, Altini 2021) | — | |
| Validation against a sleep study, with sensitivity and specificity (Menghini 2021) | — | Only simulated, on another watch's recordings |

What to expect from any wrist device: sleep is detected well, lying awake
badly. Wrist movement sensors compared with a sleep lab found 96.5% of sleep but
only 33% of wake ([Marino 2013](#references)). Seven consumer devices found at
least 93% of sleep and 18 to 54% of wake ([Chinoy 2021](#references)). These
numbers are **not** from this watch.

Heart rate helps to tell stages apart much more than to tell sleep from wake.
In one Apple Watch study, adding it to movement did not improve the detection
of wake; adding the time of night did ([Walch 2019](#references)).

## What could improve it

Suggestions, not decisions. In order of value for effort.

1. **Measure first, on a computer.** Run the watch code on the public
   [Walch recordings](#references) (31 people with a sleep study) and report
   sensitivity, specificity and total sleep time for both methods. No watch and
   no battery needed. The recordings come from another watch, so the axes and
   sample rate have to be converted. Done so far for the heart rate worn proof
   only.
2. **Then on a wrist.** A few nights with a short written diary (to bed, up,
   naps). Keep the diary out of the repository.
3. **Keep short stretches of sleep** in broken nights, instead of dropping
   everything under the one hour minimum. Risk: more false sleep.
4. **Fewer false starts in bed**, for example by asking both methods to agree
   before sleep starts. An idea to test with step 1, not a proven method.
5. **Tune the thresholds for this watch.** It uses the general values for
   sleep and not-worn; another board has its own.
6. **Time of night, then heart rate**, as extra inputs.
7. **Not now: REM and real stages.** They need frequent heart measurements,
   which cost battery.

## Battery

- Sleep tracking adds little: the accelerometer already runs to count steps,
  and the rest is a small calculation.
- The cost at night is the heart sensor. Fewer night measurements (every 30
  minutes) would save power, but make the off-wrist check weaker.
- The automatic worn check adds short readings when sleep is in doubt, also
  during *Still mode*. The experimental short-nap option adds no sensor time of
  its own.
- Keep blood oxygen off unless you want it.

Nothing here has been measured. Power changes should be checked with a current
meter or a long battery log.

## What PebbleOS users and maintainers report

Read on 25 December 2026; nothing was posted there. The numbers are upstream
report and pull request numbers in `coredevices/PebbleOS`.

| Upstream | What it says |
| --- | --- |
| report 1438 (closed) | Missed sleep, and time on the couch counted as sleep |
| report 3459 (open) | Gaps of 68 to 104 minutes after falling asleep again |
| pull request 2874 (merged, in VibbleOS) | van Hees made the default; lying awake still counts as sleep |
| pull request 1742 (closed, not merged) | Keep sleep periods under 60 minutes |
| pull request 2054 (closed, not merged) | Quiet Time that follows sleep; needs a firmer "woke up" rule |
| pull request 1670 (merged, in VibbleOS) | Heart rate variability for apps; its author measured about 2.6% battery per hour with continuous use |

## References

- Chinoy et al. 2021, *Sleep*. <https://doi.org/10.1093/sleep/zsaa291>
- Marino et al. 2013, *Sleep*. <https://doi.org/10.5665/sleep.3142>
- Menghini et al. 2021, *Sleep*. <https://doi.org/10.1093/sleep/zsaa170>
- Palotti et al. 2019, *npj Digital Medicine*. <https://doi.org/10.1038/s41746-019-0126-9>
- Altini and Kinnunen 2021, *Sensors*. <https://doi.org/10.3390/s21134302>
- van Hees et al. 2015, *PLOS ONE*. <https://doi.org/10.1371/journal.pone.0142533>
- van Hees et al. 2018, *Scientific Reports*. <https://doi.org/10.1038/s41598-018-31266-z>
- Walch et al. 2019, *Sleep*. <https://doi.org/10.1093/sleep/zsz180>
- Walch recordings, PhysioNet. <https://doi.org/10.13026/hmhs-py35>
