#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0
"""Short Italian report of the watch diary kept by VibbleOS.

The input is the .zip that the Pebble app creates from "Report a bug" > Share,
or its watch-logs.txt. Only the "Diary:" lines are read and printed. The zip
also holds phone and watch details: keep it on your computer, never commit it.

    python3 tools/night_report.py bug-report.zip --dict <package>_loghash_dict.json
"""

import argparse
import json
import re
import sys
import zipfile
from datetime import datetime, timedelta
from pathlib import Path
from zoneinfo import ZoneInfo

sys.path.insert(0, str(Path(__file__).resolve().parent / "libs" / "pebble-loghash"))

from pebble.loghashing.newlogging import parse_message

WATCH_LOG = "watch-logs.txt"
MAX_LOG_BYTES = 20 * 1024 * 1024

# "I 2026-12-26T07:10:00Z file.c:12> message", as the app writes each watch line.
# Hashed lines have no file name and line 0.
APP_LINE = re.compile(r"^\S (?P<time>\d{4}-\d\d-\d\dT\S+) \S*?:\d+> (?P<msg>.*)$")

CHECK_START = re.compile(r"Diary: sleep in doubt")
CHECK_WORN = re.compile(r"Diary: worn check found a heart rate")
CHECK_FAILED = re.compile(
    r"Diary: worn check \d+ without a heart rate: (off wrist|no reading)"
)
DISCARDED = re.compile(
    r"Diary: discarded (\d+) min of sleep begun (\d+) min ago: "
    r"(watch not worn|too much movement)"
)
DAY = re.compile(
    r"Diary: heart sensor on (\d+) s, battery used (\d+) points, over (\d+) min of tracking"
    r"(?:, screen on (\d+) s, accelerometer on (\d+) s, (\d+) wake-ups)?"
)

REASONS = {
    "watch not worn": "l'orologio non risultava al polso",
    "too much movement": "troppo movimento",
}


def read_watch_log(path):
    """Return the text of the watch log, without extracting anything to disk."""
    if not zipfile.is_zipfile(path):
        data = Path(path).read_bytes()
    else:
        with zipfile.ZipFile(path) as archive:
            try:
                info = archive.getinfo(WATCH_LOG)
            except KeyError:
                raise ValueError(
                    f"nello zip manca {WATCH_LOG}: l'orologio era collegato?"
                ) from None
            if info.file_size > MAX_LOG_BYTES:
                raise ValueError(f"{WATCH_LOG} è troppo grande")
            data = archive.read(info)
    if len(data) > MAX_LOG_BYTES:
        raise ValueError("il registro è troppo grande")
    return data.decode("utf-8", errors="replace")


def decode(text, log_dict):
    """Return the diary lines as (time, message), and the warnings about the log."""
    entries = set()
    hashed = unknown = 0
    incomplete = False
    for line in text.splitlines():
        if line.startswith("!!! Timeout"):
            incomplete = True
        match = APP_LINE.match(line)
        if not match:
            continue
        msg = match["msg"]
        if msg.startswith("NL:"):
            hashed += 1
            parsed = parse_message(f":0> {msg}", log_dict) if log_dict else None
            if not parsed:
                unknown += 1
                continue
            msg = parsed["formatted_msg"]
        if "Diary:" not in msg:
            continue
        time = datetime.fromisoformat(match["time"])
        entries.add((time, msg))

    warnings = []
    if hashed and not log_dict:
        warnings.append(
            "le righe sono codificate: serve il dizionario del pacchetto (--dict)."
        )
    elif hashed and unknown * 10 > hashed:
        warnings.append(
            f"{unknown} righe su {hashed} non si decodificano: il dizionario è di un'altra versione?"
        )
    if incomplete:
        warnings.append("il telefono non ha ricevuto tutto il registro.")
    return sorted(entries), warnings


def night_of(time):
    """The morning a night belongs to: from 18:00 on, it is the next one."""
    return (time + timedelta(hours=6)).date()


def build_report(entries, tz):
    """Group the diary by night and by day, and return the report lines."""
    nights = {}
    days = []

    def night(time):
        return nights.setdefault(
            night_of(time),
            {"asked": 0, "worn": 0, "off": 0, "none": 0, "discarded": []},
        )

    for utc_time, msg in entries:
        time = utc_time.astimezone(tz)
        if CHECK_START.search(msg):
            night(time)["asked"] += 1
        elif CHECK_WORN.search(msg):
            night(time)["worn"] += 1
        elif found := CHECK_FAILED.search(msg):
            night(time)["off" if found[1] == "off wrist" else "none"] += 1
        elif found := DISCARDED.search(msg):
            begun = time - timedelta(minutes=int(found[2]))
            night(begun)["discarded"].append((begun, int(found[1]), found[3]))
        elif found := DAY.search(msg):
            # Written when the next day starts, about the day before
            values = [int(value) if value is not None else None for value in found.groups()]
            days.append((time.date() - timedelta(days=1), *values))

    lines = []
    for date, data in sorted(nights.items()):
        lines.append(f"Notte fino al {date:%d/%m}")
        if data["discarded"]:
            for begun, minutes, reason in sorted(data["discarded"]):
                lines.append(
                    f"  Sonno scartato: {minutes} min dalle {begun:%H:%M}, perché {REASONS[reason]}."
                )
        else:
            lines.append("  Nessun sonno scartato annotato.")
        answered = data["worn"] + data["off"] + data["none"]
        checks = max(data["asked"], answered)
        if checks:
            outcomes = [
                (data["worn"], "al polso"),
                (data["off"], "fuori polso"),
                (data["none"], "senza lettura"),
                (checks - answered, "senza esito annotato"),
            ]
            detail = ", ".join(f"{count} {label}" for count, label in outcomes if count)
            lines.append(f"  Controlli del battito: {checks} ({detail}).")

    for date, seconds, points, minutes, screen, accel, wakeups in days:
        line = (
            f"Giorno {date:%d/%m}: sensore del cuore acceso {seconds} s ({seconds // 60} min), "
            f"carica calata {points} punti, su {minutes // 60} h {minutes % 60:02d} min seguite."
        )
        if screen is not None:
            line += (
                f" Schermo acceso {screen} s ({screen // 60} min), "
                f"accelerometro attivo {accel} s ({accel // 60} min), {wakeups} risvegli."
            )
        lines.append(line)
    if not days:
        lines.append(
            "Sensore e carica: nessun riepilogo ancora (si scrive dopo mezzanotte; "
            "un riavvio fa ripartire il conto)."
        )
    if nights:
        lines.append(
            "Il sonno tenuto non è scritto nel diario, e gli scarti sotto circa un'ora nemmeno: "
            "guarda Salute."
        )
    return lines


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "log", help="zip creato dall'app Pebble, o il suo watch-logs.txt"
    )
    parser.add_argument(
        "--dict", dest="log_dict", help="loghash_dict.json dello stesso pacchetto"
    )
    parser.add_argument(
        "--tz", default="Europe/Rome", help="fuso orario (default: %(default)s)"
    )
    args = parser.parse_args(argv)

    try:
        log_dict = None
        if args.log_dict:
            log_dict = json.loads(Path(args.log_dict).read_text(encoding="utf-8"))
        entries, warnings = decode(read_watch_log(args.log), log_dict)
        tz = ZoneInfo(args.tz)
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        print(f"Errore: {error}", file=sys.stderr)
        return 1

    for warning in warnings:
        print(f"Attenzione: {warning}")
    if not entries:
        print(
            "Nessuna riga del diario. Serve VibbleOS prova4 o successiva, con Monitora salute acceso."
        )
        return 0
    print(f"Diario dell'orologio (orari {args.tz})")
    print("\n".join(build_report(entries, tz)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
