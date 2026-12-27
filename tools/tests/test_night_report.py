# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

# All the log lines here are invented.

import json
import sys
import zipfile
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from tools import night_report

DICT = {
    "new_logging_version": "NL0102",
    "100": {
        "msg": "Diary: sleep in doubt, checking that the watch is worn",
        "level": "100",
    },
    "200": {
        "msg": "Diary: worn check found a heart rate, the watch is worn",
        "level": "100",
    },
    "300": {"msg": "Diary: worn check %hhu without a heart rate: %s", "level": "100"},
    "400": {
        "msg": "Diary: discarded %hu min of sleep begun %lu min ago: %s",
        "level": "100",
    },
    "500": {
        "msg": "Diary: heart sensor on %lu s, battery used %hu points, over %hu min of tracking",
        "level": "100",
    },
    "600": {"msg": "Private line %s", "level": "100"},
}


def hashed(time, key, args=""):
    return f"I {time} :0> NL:{int(key):x}{args}"


LOG = "\n".join(
    [
        "# Device logs:",
        "=== Generation: 0 ===",
        # 25/12 23:00 UTC is 26/12 00:00 in Italy: 1240 s, 6 points, 1380 min
        hashed("2026-12-25T23:00:05Z", 500, " 4d8 6 564"),
        hashed("2026-12-26T01:00:00Z", 100),
        hashed("2026-12-26T01:01:00Z", 200),
        hashed("2026-12-26T02:00:00Z", 100),
        hashed("2026-12-26T02:01:00Z", 300, " 1 `off wrist`"),
        # 95 min begun 215 min before 06:00 UTC
        hashed("2026-12-26T06:00:00Z", 400, " 5f d7 `watch not worn`"),
        hashed("2026-12-26T06:00:30Z", 600, " `do-not-print`"),
    ]
)


def write_inputs(tmp_path, log):
    archive = tmp_path / "bug-report.zip"
    with zipfile.ZipFile(archive, "w") as out:
        out.writestr("watch-logs.txt", log)
        out.writestr("full_logs.txt", "phone-only-secret")
    log_dict = tmp_path / "loghash_dict.json"
    log_dict.write_text(json.dumps(DICT))
    return str(archive), str(log_dict)


def run(capsys, *args):
    code = night_report.main(list(args))
    captured = capsys.readouterr()
    return code, captured.out, captured.err


def test_night_and_day(tmp_path, capsys):
    archive, log_dict = write_inputs(tmp_path, LOG)

    code, out, _ = run(capsys, archive, "--dict", log_dict)

    assert code == 0
    assert "Notte fino al 26/12" in out
    assert (
        "Sonno scartato: 95 min dalle 03:25, perché l'orologio non risultava al polso."
        in out
    )
    assert "Controlli del battito: 2 (1 al polso, 1 fuori polso)." in out
    assert (
        "Giorno 25/12: sensore del cuore acceso 1240 s (20 min), carica calata 6 punti, "
        "su 23 h 00 min seguite." in out
    )
    assert "Attenzione" not in out
    assert "do-not-print" not in out
    assert "secret" not in out


def test_day_counters(tmp_path, capsys):
    path = tmp_path / "watch-logs.txt"
    path.write_text(
        "I 2026-12-25T23:00:05Z activity.c:939> Diary: heart sensor on 1240 s, battery used 6 "
        "points, over 1380 min of tracking, screen on 300 s, accelerometer on 1200 s, "
        "12345 wake-ups\n"
    )

    code, out, _ = run(capsys, str(path))

    assert code == 0
    assert (
        "Giorno 25/12: sensore del cuore acceso 1240 s (20 min), carica calata 6 punti, "
        "su 23 h 00 min seguite. Schermo acceso 300 s (5 min), accelerometro attivo 1200 s "
        "(20 min), 12345 risvegli." in out
    )


def test_repeated_dump_counts_once(tmp_path, capsys):
    archive, log_dict = write_inputs(tmp_path, f"{LOG}\n{LOG}\n")

    _, out, _ = run(capsys, archive, "--dict", log_dict)

    assert "Controlli del battito: 2 (" in out


def test_evening_belongs_to_next_morning(tmp_path, capsys):
    # 22:30 UTC is 23:30 in Italy
    log = hashed("2026-12-25T22:30:00Z", 100)
    archive, log_dict = write_inputs(tmp_path, log)

    _, out, _ = run(capsys, archive, "--dict", log_dict)

    assert "Notte fino al 26/12" in out
    assert "Nessun sonno scartato annotato." in out
    assert "1 (1 senza esito annotato)" in out
    assert "nessun riepilogo ancora" in out


def test_plain_text_log(tmp_path, capsys):
    path = tmp_path / "watch-logs.txt"
    path.write_text(
        "I 2026-12-26T01:00:00Z activity.c:1> Diary: sleep in doubt, checking\n"
    )

    code, out, _ = run(capsys, str(path))

    assert code == 0
    assert "Controlli del battito: 1" in out


def test_wrong_dictionary_is_reported(tmp_path, capsys):
    archive, log_dict = write_inputs(tmp_path, hashed("2026-12-26T01:00:00Z", 999))

    _, out, _ = run(capsys, archive, "--dict", log_dict)

    assert "dizionario è di un'altra versione" in out
    assert "Nessuna riga del diario" in out


def test_missing_dictionary_is_reported(tmp_path, capsys):
    archive, _ = write_inputs(tmp_path, LOG)

    _, out, _ = run(capsys, archive)

    assert "serve il dizionario" in out


def test_partial_log_is_reported(tmp_path, capsys):
    log = LOG + "\n!!! Timeout receiving logs for this generation !!!\n"
    archive, log_dict = write_inputs(tmp_path, log)

    _, out, _ = run(capsys, archive, "--dict", log_dict)

    assert "non ha ricevuto tutto" in out


@pytest.mark.parametrize("name", ["full_logs.txt", None])
def test_unusable_input(tmp_path, capsys, name):
    path = tmp_path / "other.zip"
    if name:
        with zipfile.ZipFile(path, "w") as out:
            out.writestr(name, "x")

    code, _, err = run(capsys, str(path))

    assert code == 1
    assert "Errore" in err
