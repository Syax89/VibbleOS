# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

"""Screens in Italian with the largest text, to find strings that are cut.

Runs only on a build with CONFIG_GRAPHICS_TEXT_CLIP_LOG=y, in which the
firmware logs each string that does not fit its box. Every screen is saved in
the test's results directory, and clipped.tsv names the cut strings and the
screen that first showed each. Needs msgfmt, as the language pack does.

    pbl -b build-clip configure --board qemu_pebble/m33 -DCONFIG_PLATFORM_EMERY=y \\
        -DCONFIG_GRAPHICS_TEXT_CLIP_LOG=y -DCONFIG_NIMBLE_HCI_DRIVER=y pebble/apps/normal
    pbl -b build-clip build qemu_image_micro qemu_image_spi bundle
    pbl -b build-clip itest --no-build --bt-hci virtual -k text_clip
"""

import os
import re
import subprocess
import sys
import time
from pathlib import Path

import pytest
from harness.errors import WatchTimeout
from pebble_harness.notifications import _blobdb
from pebble_harness.ui import Button

pytestmark = [
    pytest.mark.requires_config("CONFIG_GRAPHICS_TEXT_CLIP_LOG"),
    pytest.mark.platforms("emery"),
    pytest.mark.device_types("qemu"),
]

TOPDIR = Path(__file__).resolve().parents[4]
PO = TOPDIR / "pebble" / "lang" / "it_IT" / "it_IT.po"
PREFS_DB = 0x07
CLIP = re.compile(r"TXTCLIP lines=(\d+) fit=(\d+) box=(\d+x\d+) <<(.*)>>")

QUICK_ACTIONS_SETUP = "07e0d9cb-8957-4bf7-9d42-aaaaaaaaaaaa"
AUTO_LOCK_TOGGLE = "e8b3a69f-a457-4a77-9e1d-996d8e2671c5"
WORKOUT = "fef82c82-7176-4e22-88de-35a3fc18d43f"
SETTINGS = "07e0d9cb-8957-4bf7-9d42-35bf47caadfe"
APPS = {
    "health": "36d8c6ed-4c83-4fa1-a9e2-8f12dc941f8c",
    "alarms": "67a32d95-ef69-46d4-a0b9-854cc62f97f9",
    "music": "1f03293d-47af-4f28-b960-f2b02a6dd757",
    "notifications": "b2cae818-10f8-46df-ad2b-98ad2254a3c1",
    "weather": "61b22bc8-1e29-460d-a236-3fe409a439ff",
}

# Rows of the Settings menu, counted from the top
DISPLAY_ROW = 5
HEALTH_ROW = 6
BATTERY_ROW = 9
MAX_ROWS = 24


class _Key:
    def __init__(self, name):
        self.bytes = name.encode() + b"\0"


class Scan:
    def __init__(self, ui, dut, out):
        self.ui, self.dut, self.out = ui, dut, out
        self.count = 0
        self.mark = dut.logs.mark()
        self.clipped = []

    def pref(self, key, value):
        _blobdb(self.dut.protocol, "insert", PREFS_DB, _Key(key), bytes.fromhex(value))

    def shot(self, name):
        """Save the settled screen and note the strings cut since the last one."""
        time.sleep(0.5)
        try:
            image = self.ui.wait_idle(timeout=6)
        except WatchTimeout:
            image = self.ui.screenshot()
        self.count += 1
        name = f"{self.count:03d}-{name}"
        image.save(os.path.join(self.out, f"{name}.png"))
        records = self.dut.logs.records
        for record in records[self.mark :]:
            if found := CLIP.search(record.message):
                self.clipped.append((name, *found.groups()))
        self.mark = len(records)
        return image.tobytes()

    def press(self, button, presses=1):
        for _ in range(presses):
            self.ui.press(button)
            time.sleep(0.2)

    def settings(self, row):
        self.ui.go_home()
        self.ui.launch_app(SETTINGS)
        time.sleep(1)
        self.press(Button.DOWN, row)

    def scroll_through(self, name):
        previous = self.shot(name)
        for _ in range(MAX_ROWS // 3):
            self.press(Button.DOWN, 3)
            current = self.shot(name)
            if current == previous:
                break
            previous = current

    def every_settings_menu(self):
        previous = None
        for row in range(MAX_ROWS):
            self.settings(row)
            current = self.shot(f"settings-{row}")
            if current == previous:
                break
            previous = current
            self.press(Button.SELECT)
            self.scroll_through(f"settings-{row}-menu")

    def launch(self, app, name, presses=0):
        self.ui.go_home()
        self.ui.launch_app(app)
        time.sleep(1)
        self.shot(name)
        for step in range(presses):
            self.press(Button.SELECT)
            self.shot(f"{name}-{step + 1}")

    def notices(self):
        self.launch(QUICK_ACTIONS_SETUP, "quick-actions")
        self.launch(AUTO_LOCK_TOGGLE, "auto-lock")

        # Stand-By Mode, the second row of Battery: off, then on for its notice
        self.settings(BATTERY_ROW)
        self.press(Button.SELECT)
        self.press(Button.DOWN)
        self.press(Button.SELECT)
        time.sleep(1)
        self.press(Button.SELECT)
        self.shot("stand-by-notice")
        time.sleep(4)

        # Dark Mode is above the last row of Display, sunset is its fourth choice
        self.settings(DISPLAY_ROW)
        self.press(Button.SELECT)
        self.press(Button.DOWN, MAX_ROWS)
        self.press(Button.UP)
        self.press(Button.SELECT)
        self.press(Button.DOWN, 3)
        self.shot("dark-mode-choices")
        self.press(Button.SELECT)
        self.shot("sunset-notice")
        time.sleep(4)

        self.ui.go_home()
        self.pref("chargeLimitPct", "50")
        self.dut.set_battery(85, charging=True)
        self.shot("charge-paused")
        time.sleep(4)
        self.dut.set_battery(85, charging=False)
        self.pref("chargeLimitPct", "00")

        # Health on, heart rate during activity off
        self.pref("activityPreferences", "a406581b0100001e00")
        self.pref("hrmPreferences", "010000")
        time.sleep(2)
        self.settings(HEALTH_ROW)
        self.press(Button.SELECT)
        self.scroll_through("health-on")
        self.launch(WORKOUT, "workout", presses=3)


def test_italian_large_text(ui, dut, test_results_dir):
    from libpebble2.services.putbytes import PutBytes, PutBytesType

    os.makedirs(test_results_dir, exist_ok=True)
    pack = os.path.join(test_results_dir, "it_IT.pbl")
    subprocess.run(
        [sys.executable, str(TOPDIR / "tools" / "language_pack.py"), str(PO), pack],
        check=True,
    )
    with open(pack, "rb") as f:
        PutBytes(
            dut.protocol, PutBytesType.File, f.read(), bank=0, filename="lang"
        ).send()
    time.sleep(5)

    scan = Scan(ui, dut, test_results_dir)
    scan.pref("systemTextSize", "03")
    scan.every_settings_menu()
    scan.notices()
    for name, app in APPS.items():
        scan.launch(app, name)

    report = os.path.join(test_results_dir, "clipped.tsv")
    with open(report, "w", encoding="utf-8") as f:
        f.write("screen\tlines\tfit\tbox\ttext\n")
        f.writelines("\t".join(row) + "\n" for row in scan.clipped)

    assert not scan.clipped, f"{len(scan.clipped)} strings cut, see {report}"
