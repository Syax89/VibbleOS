#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 VibbleOS
# SPDX-License-Identifier: Apache-2.0
"""Short report of the VPERF measurements in a VibbleOS log.

Build the firmware with CONFIG_VIBBLE_PERF=y, then read a watch log (or the
bug-report zip) and optionally a build log or ELF for the flash and RAM size.

    python3 tools/perf_report.py watch-logs.txt --dict loghash_dict.json
    python3 tools/perf_report.py uart1.log --build-log build.log
    python3 tools/perf_report.py watch-logs.txt --elf build/pebbleos.elf
"""

import argparse
import json
import re
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "libs" / "pebble-loghash"))

from pebble.loghashing.newlogging import parse_message

WATCH_LOG = "watch-logs.txt"
MAX_LOG_BYTES = 20 * 1024 * 1024

BOOT_PHASES = [
    ("main", "main thread"),
    ("devices", "devices"),
    ("time", "clock restored"),
    ("splash", "boot splash started"),
    ("clock", "clocks"),
    ("log", "log storage"),
    ("debug", "debug log"),
    ("early", "early services"),
    ("resources", "resources"),
    ("display", "display"),
    ("bluetooth", "Bluetooth"),
    ("services", "services"),
    ("ready", "init done"),
    ("launcher", "launcher"),
    ("first_app", "first app started"),
    ("first_frame", "first frame on screen"),
]

BOOT_RE = re.compile(r"VPERF boot (\w+) (\d+)")
STAT_RE = re.compile(r"VPERF stat (\d+) (\d+) (\d+) (\d+)")
IDLE_RE = re.compile(r"VPERF idle (\d+) (\d+)")
COMP_RE = re.compile(r"VPERF comp (\w+) (\d+)")
WAKE_RE = re.compile(r"VPERF wake (\d+) (\d+)")

# ARM exception numbers of the wake-up sources, for readable names.
SYSTEM_EXCEPTIONS = {
    0: "unknown",
    2: "NMI",
    3: "HardFault",
    4: "MemManage",
    5: "BusFault",
    6: "UsageFault",
    7: "SecureFault",
    11: "SVCall",
    12: "DebugMonitor",
    14: "PendSV",
    15: "SysTick",
}
REGION_RE = re.compile(r"^\s*(FLASH|RAM):\s+(\d+)\s+B\s+(\d+)\s+KB\s+([\d.]+)%")


def read_log(path):
    """Return the text of a log file, or of watch-logs.txt inside a bug report zip."""
    source = Path(path)
    if not zipfile.is_zipfile(source):
        data = source.read_bytes()
    else:
        with zipfile.ZipFile(source) as archive:
            try:
                info = archive.getinfo(WATCH_LOG)
            except KeyError:
                raise ValueError(f"the zip has no {WATCH_LOG}") from None
            if info.file_size > MAX_LOG_BYTES:
                raise ValueError(f"{WATCH_LOG} is too large")
            data = archive.read(info)
    if len(data) > MAX_LOG_BYTES:
        raise ValueError("the log is too large")
    return data.decode("utf-8", errors="replace")


def decode_lines(text, log_dict):
    """Yield (message, warnings) for each line, de-hashing watch log lines."""
    warnings = set()
    hashed = unknown = 0
    lines = []
    for line in text.splitlines():
        msg = line
        if "NL:" in line:
            hashed += 1
            if log_dict is None:
                warnings.add("hashed lines need the package log dictionary (--dict)")
                continue
            parsed = parse_message(":0> " + line[line.index("NL:") :], log_dict)
            if not parsed:
                unknown += 1
                continue
            msg = parsed["formatted_msg"]
        lines.append(msg)
    if hashed and log_dict and unknown * 10 > hashed:
        warnings.add("many hashed lines did not decode: wrong dictionary?")
    return lines, sorted(warnings)


def parse_events(lines):
    boot = {}
    snapshots = []
    current = None
    menu = {}
    for line in lines:
        match = BOOT_RE.search(line)
        if match:
            boot.setdefault(match[1], int(match[2]))
            continue
        match = STAT_RE.search(line)
        if match:
            current = {
                "uptime_ms": int(match[1]),
                "run_ms": int(match[2]),
                "wakeups": int(match[3]),
                "clock_hz": int(match[4]),
                "idle_ms": {},
                "components_ms": {},
                "wake_sources": {},
            }
            snapshots.append(current)
            continue
        match = IDLE_RE.search(line)
        if match and current is not None:
            current["idle_ms"][int(match[1])] = int(match[2])
            continue
        match = COMP_RE.search(line)
        if match and current is not None:
            current["components_ms"][match[1]] = int(match[2])
            continue
        match = WAKE_RE.search(line)
        if match and current is not None:
            current["wake_sources"][int(match[1])] = int(match[2])
            continue
        # The existing menu-open diagnostic has the same purpose: phases in ms.
        match = re.search(r"MENUOPEN (\w+) (\d+)", line)
        if match:
            name, value = match[1], int(match[2])
            if name == "input":
                menu = {"input": value}
            elif menu:
                menu.setdefault(name, value)
    return boot, snapshots, menu


def parse_build_log(path):
    regions = {}
    for line in Path(path).read_text(encoding="utf-8", errors="replace").splitlines():
        match = REGION_RE.match(line)
        if match:
            regions[match[1].lower()] = {
                "used": int(match[2]),
                "total": int(match[3]) * 1024,
                "percent": match[4],
            }
    return regions


def elf_sizes(path):
    sys.path.insert(0, str(Path(__file__).resolve().parent / "footprint"))
    import footprint

    with open(path, "rb") as elf:
        report = footprint.Footprint(elf, str(Path(__file__).resolve().parents[1]))
        return {
            "rom": report.tree("rom").size,
            "ram": report.tree("ram").size,
        }


def format_seconds(ms):
    seconds = ms / 1000.0
    return f"{seconds:.3f} s ({ms} ms)"


def build_report(boot, snapshots, menu, regions, elf, source):
    out = ["VibbleOS performance report", f"Log: {source}"]
    if boot:
        out.append("")
        out.append("Start, measured in microseconds from the main thread (log VPERF boot)")
        total = 0
        for name, label in BOOT_PHASES:
            if name not in boot:
                continue
            value = boot[name]
            delta = value - total
            total = value
            out.append(f"  {label:<24} {value:>8} us  (+{delta} us)")
    if snapshots:
        snap = snapshots[-1]
        uptime = snap["uptime_ms"]
        out.append("")
        out.append("CPU and wake-ups, measured since boot")
        out.append(f"  uptime:       {format_seconds(uptime)}")
        if uptime > 0:
            share = 100.0 * snap["run_ms"] / uptime
            out.append(f"  CPU active:   {format_seconds(snap['run_ms'])} ({share:.1f}%)")
        else:
            out.append(f"  CPU active:   {format_seconds(snap['run_ms'])}")
        for index in sorted(snap["idle_ms"]):
            ms = snap["idle_ms"][index]
            pct = 100.0 * ms / uptime if uptime else 0.0
            out.append(f"  idle state {index}: {format_seconds(ms)} ({pct:.1f}%)")
        per_min = snap["wakeups"] * 60000 / uptime if uptime else 0.0
        out.append(f"  wake-ups:     {snap['wakeups']} ({per_min:.1f}/min)")
        wake_sources = snap.get("wake_sources", {})
        if wake_sources:
            out.append("  wake-up sources (waking exception, since boot):")
            ordered = sorted(wake_sources.items(), key=lambda item: (-item[1], item[0]))
            for exception, count in ordered[:8]:
                if exception == 0:
                    name = SYSTEM_EXCEPTIONS[0]
                elif exception >= 16:
                    name = f"IRQ {exception - 16}"
                else:
                    name = SYSTEM_EXCEPTIONS.get(exception, f"exception {exception}")
                share = 100.0 * count / snap["wakeups"] if snap["wakeups"] else 0.0
                out.append(f"    {name:<16} {count:>9} ({share:.1f}%)")
        out.append(f"  CPU clock:    {snap['clock_hz'] / 1e6:.1f} MHz")
        cycles = snap["run_ms"] * snap["clock_hz"] // 1000
        out.append(
            f"  cycles while active: {cycles:,} (estimated from CPU time at this clock)"
        )
        out.append("")
        out.append("On-time per component, measured since boot")
        labels = {
            "backlight": "screen light",
            "heart": "heart sensor",
            "accel": "accelerometer",
            "speaker": "speaker",
            "vibration": "vibration",
            "touch": "touch (est.)",
        }
        if snap["components_ms"]:
            for name, label in labels.items():
                if name in snap["components_ms"]:
                    ms = snap["components_ms"][name]
                    pct = 100.0 * ms / uptime if uptime else 0.0
                    out.append(f"  {label:<18} {format_seconds(ms)} ({pct:.1f}%)")
                else:
                    out.append(f"  {label:<18} not in log")
        else:
            out.append("  not in log")
        if len(snapshots) > 1:
            out.append(f"  ({len(snapshots)} snapshots; showing the latest, totals since boot)")
    if menu:
        out.append("")
        out.append("Menu opening, measured in milliseconds since boot (log MENUOPEN)")
        previous = None
        for name in (
            "input",
            "event",
            "start",
            "clear",
            "loaded",
            "thread",
            "main",
            "window",
            "transition",
            "frame",
            "done",
        ):
            if name not in menu:
                continue
            value = menu[name]
            delta = "" if previous is None else f"  (+{value - previous} ms)"
            out.append(f"  {name:<12} {value} ms{delta}")
            previous = value
    if regions:
        out.append("")
        out.append("Flash and RAM, read from the linker output")
        for kind in ("flash", "ram"):
            if kind not in regions:
                continue
            region = regions[kind]
            out.append(
                f"  {kind.upper():<5} {region['used']:,} B of {region['total']:,} B "
                f"({region['percent']}%)"
            )
    if elf:
        out.append("")
        out.append("Flash and RAM, read from the ELF")
        out.append(f"  ROM    {elf['rom']:,} B")
        out.append(f"  RAM    {elf['ram']:,} B")
    if len(out) == 2:
        out.append("")
        out.append("No VPERF lines found. Build with CONFIG_VIBBLE_PERF=y and log it.")
    return "\n".join(out)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("log", help="watch log, emulator log or the Pebble app bug-report zip")
    parser.add_argument("--dict", dest="log_dict", help="loghash dictionary of the same package")
    parser.add_argument("--build-log", help="build log with the linker memory region lines")
    parser.add_argument("--elf", help="firmware ELF for the ROM and RAM footprint")
    parser.add_argument("--json", metavar="FILE", help="also write the parsed values as JSON")
    args = parser.parse_args(argv)

    try:
        log_dict = None
        if args.log_dict:
            log_dict = json.loads(Path(args.log_dict).read_text(encoding="utf-8"))
        lines, warnings = decode_lines(read_log(args.log), log_dict)
        boot, snapshots, menu = parse_events(lines)
        regions = parse_build_log(args.build_log) if args.build_log else {}
        elf = elf_sizes(args.elf) if args.elf else None
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1
    except ImportError as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1

    for warning in warnings:
        print(f"Warning: {warning}", file=sys.stderr)
    if not boot and not snapshots and not menu:
        print(
            "No VPERF lines found. Build with CONFIG_VIBBLE_PERF=y and collect the watch log.",
            file=sys.stderr,
        )
        return 1
    print(build_report(boot, snapshots, menu, regions, elf, args.log))
    if args.json:
        data = {
            "boot_us": boot,
            "snapshots": snapshots,
            "menu_ms": menu,
            "regions": regions,
            "elf": elf,
        }
        Path(args.json).write_text(json.dumps(data, indent=1) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
