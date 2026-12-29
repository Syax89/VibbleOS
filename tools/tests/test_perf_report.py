# SPDX-FileCopyrightText: 2026 VibbleOS
# SPDX-License-Identifier: Apache-2.0

# All the log lines here are invented.

import json
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from tools import perf_report

LOG = "\n".join(
    [
        "I 2026-12-29T05:00:00Z main.c:1> VPERF boot main 0",
        "I 2026-12-29T05:00:00Z main.c:1> VPERF boot devices 1200",
        "I 2026-12-29T05:00:00Z main.c:1> VPERF boot time 2300",
        "I 2026-12-29T05:00:00Z main.c:1> VPERF boot first_frame 80000",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF stat 60000 4200 123 240000000",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF idle 0 55000",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF idle 1 800",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF wake 30 100",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF wake 15 20",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF wake 0 3",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF comp backlight 3200",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF comp heart 750",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF comp accel 50000",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF comp speaker 0",
        "I 2026-12-29T05:01:00Z perf.c:1> VPERF comp vibration 125",
        "I 2026-12-29T05:00:02Z watchface.c:1> MENUOPEN input 5000",
        "I 2026-12-29T05:00:02Z launcher.c:1> MENUOPEN main 5200",
        "I 2026-12-29T05:00:02Z launcher.c:1> MENUOPEN window 5300",
        "I 2026-12-29T05:00:02Z compositor.c:1> MENUOPEN done 5600",
    ]
)

BUILD_LOG = """\
Memory region         Used Size  Region Size  %age Used
           FLASH:     2102124 B      3068 KB     66.91%
             RAM:      215648 B       511 KB     41.21%
"""


def run(capsys, *args):
    code = perf_report.main(list(args))
    captured = capsys.readouterr()
    return code, captured.out, captured.err


def test_report(tmp_path, capsys):
    path = tmp_path / "watch-logs.txt"
    path.write_text(LOG)
    build_log = tmp_path / "build.log"
    build_log.write_text(BUILD_LOG)
    output = tmp_path / "report.json"

    code, out, err = run(
        capsys, str(path), "--build-log", str(build_log), "--json", str(output)
    )

    assert code == 0
    assert err == ""
    assert "main thread" in out and "0 us" in out
    assert "devices" in out and "+1200 us" in out
    assert "first frame on screen" in out
    assert "CPU active:   4.200 s (4200 ms) (7.0%)" in out
    assert "wake-ups:     123 (123.0/min)" in out
    assert "wake-up sources (waking exception, since boot):" in out
    assert "    IRQ 14                 100 (81.3%)" in out
    assert "    SysTick                 20 (16.3%)" in out
    assert "    unknown                  3 (2.4%)" in out
    assert "cycles while active: 1,008,000,000 (estimated" in out
    assert "screen light       3.200 s (3200 ms) (5.3%)" in out
    assert "accelerometer      50.000 s (50000 ms) (83.3%)" in out
    assert "done" in out and "+300 ms" in out
    assert "FLASH 2,102,124 B of 3,141,632 B (66.91%)" in out
    assert "RAM   215,648 B of 523,264 B (41.21%)" in out
    data = json.loads(output.read_text())
    assert data["boot_us"]["first_frame"] == 80000
    assert data["snapshots"][-1]["wakeups"] == 123
    assert data["snapshots"][-1]["wake_sources"] == {"30": 100, "15": 20, "0": 3}
    assert data["regions"]["flash"]["percent"] == "66.91"


def test_hashed_watch_log(tmp_path, capsys):
    log_dict = {
        "new_logging_version": "NL0102",
        "10": {"msg": "VPERF boot %s %u", "level": "100"},
        "20": {"msg": "VPERF stat %u %u %u %u", "level": "100"},
    }
    log = "\n".join(
        [
            "I 2026-12-29T05:00:00Z :0> NL:a `main` 0",
            "I 2026-12-29T05:00:00Z :0> NL:a `devices` 7d0",
            "I 2026-12-29T05:01:00Z :0> NL:14 ea60 1068 7b e4e1c00",
        ]
    )
    path = tmp_path / "watch-logs.txt"
    path.write_text(log)
    dictionary = tmp_path / "dict.json"
    dictionary.write_text(json.dumps(log_dict))

    code, out, err = run(capsys, str(path), "--dict", str(dictionary))

    assert code == 0
    assert err == ""
    assert "devices" in out and "+2000 us" in out
    assert "wake-ups:     123 (" in out


def test_zip_and_missing_log(capsys, tmp_path):
    archive = tmp_path / "bug-report.zip"
    with zipfile.ZipFile(archive, "w") as out:
        out.writestr("watch-logs.txt", LOG)
    code, out, _ = run(capsys, str(archive))
    assert code == 0 and "wake-ups:     123" in out

    other = tmp_path / "other.zip"
    with zipfile.ZipFile(other, "w") as out:
        out.writestr("phone.txt", "x")
    code, _, err = run(capsys, str(other))
    assert code == 1 and "Error:" in err


def test_no_data(tmp_path, capsys):
    path = tmp_path / "empty.log"
    path.write_text("I 2026-12-29T05:00:00Z main.c:1> hello\n")
    code, _, err = run(capsys, str(path))
    assert code == 1
    assert "No VPERF lines" in err
