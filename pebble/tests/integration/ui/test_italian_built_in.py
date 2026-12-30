# SPDX-FileCopyrightText: 2026 VibbleOS contributors
# SPDX-License-Identifier: Apache-2.0

"""Italian built into the Time 2 firmware: choose it, upgrade from the old pack,
and keep installing other packs from the phone."""

import os
import time
from pathlib import Path

import pytest
from harness.errors import WatchTimeout
from pebble_harness.notifications import _blobdb
from pebble_harness.ui import Button

pytestmark = [pytest.mark.platforms("emery"), pytest.mark.device_types("qemu")]

TOPDIR = Path(__file__).resolve().parents[4]
FIXTURES = TOPDIR / "pebble" / "tests" / "unit" / "support" / "fixtures" / "resources"
SETTINGS = "07e0d9cb-8957-4bf7-9d42-35bf47caadfe"
PREFS_DB = 0x07


class _Key:
    def __init__(self, name):
        self.bytes = name.encode() + b"\0"


class Cap:
    def __init__(self, ui, out):
        self.ui, self.out = ui, out
        self.n = 0

    def shot(self, name):
        time.sleep(0.6)
        try:
            image = self.ui.wait_idle(timeout=5)
        except WatchTimeout:
            image = self.ui.screenshot()
        self.n += 1
        fn = os.path.join(self.out, f"{self.n:02d}-{name}.png")
        image.save(fn)
        print("shot", fn, self.ui.window_stack(), flush=True)

    def press(self, button, presses=1):
        for _ in range(presses):
            self.ui.press(button)
            time.sleep(0.25)


def _send_file(dut, data, filename):
    from libpebble2.services.putbytes import PutBytes, PutBytesType

    PutBytes(dut.protocol, PutBytesType.File, data, bank=0, filename=filename).send()


def _pref(dut, key, value):
    _blobdb(dut.protocol, "insert", PREFS_DB, _Key(key), bytes.fromhex(value))


def _open_language(cap, dut, first_time):
    # Keep the Display menu at the Standard preset so "Light settings" stays hidden.
    _pref(dut, "lightPreset", "01")
    time.sleep(0.3)
    cap.ui.go_home()
    cap.ui.launch_app(SETTINGS)
    time.sleep(1)
    # Settings remembers the last top-level entry used (Display) until a restart.
    if first_time:
        cap.press(Button.DOWN, 2)
    cap.press(Button.SELECT)
    time.sleep(0.5)
    # Display at the Standard preset: Light preset, Wake on motion,
    # Backlight Color, Orientation, Text Size, Language.
    cap.press(Button.DOWN, 5)
    cap.press(Button.SELECT)
    time.sleep(0.5)


def test_italian_built_in(ui, dut, test_results_dir):
    os.makedirs(test_results_dir, exist_ok=True)
    ui.go_home()
    time.sleep(0.5)
    cap = Cap(ui, test_results_dir)

    # 1. Fresh watch, no .pbl: Language has English and Italiano; pick Italiano.
    _open_language(cap, dut, first_time=True)
    cap.shot("language-built-in")
    cap.press(Button.DOWN)
    cap.shot("language-italiano-selected")
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("display-in-italian")
    cap.press(Button.BACK)
    time.sleep(0.6)
    cap.shot("settings-in-italian")
    cap.press(Button.BACK)
    time.sleep(0.6)

    # 2. Back to English from the same menu, then Italian again.
    _open_language(cap, dut, first_time=False)
    cap.shot("language-italian-current")
    cap.press(Button.UP)
    cap.shot("language-english-selected")
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("display-in-english")
    _open_language(cap, dut, first_time=False)
    cap.press(Button.DOWN)
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("display-in-italian-again")

    # 3. Old Italian pack installed from the phone: one Italiano, still Italian.
    _send_file(dut, (FIXTURES / "it_CH.pbpack").read_bytes(), "lang")
    time.sleep(4)
    ui.go_home(timeout=15)
    _pref(dut, "language", "00")
    _pref(dut, "langEnglish", "00")
    time.sleep(1)
    dut.reset()
    ui.wait_idle(timeout=30)
    time.sleep(2)
    _open_language(cap, dut, first_time=True)
    cap.shot("language-with-old-pack")
    cap.press(Button.UP)
    cap.shot("language-with-old-pack-up")
    cap.press(Button.DOWN)
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("display-after-old-pack")

    # 4. Another pack from the phone still installs and can be chosen.
    _send_file(dut, (FIXTURES / "fr_FR.pbpack").read_bytes(), "lang-add")
    time.sleep(4)
    _open_language(cap, dut, first_time=False)
    cap.shot("language-with-french")
    cap.press(Button.DOWN)
    cap.shot("language-french-selected")
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("display-in-french")

    # 5. Back to built-in Italian.
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("language-french-current")
    cap.press(Button.UP)
    cap.press(Button.SELECT)
    time.sleep(0.5)
    cap.shot("display-in-italian-from-french")
