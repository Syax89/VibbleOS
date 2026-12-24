#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 VibbleOS contributors
# SPDX-License-Identifier: Apache-2.0
"""Build an installable language pack (.pbl) from a gettext .po catalog.

The pack carries the translation only: fonts are left empty, so the watch keeps
using its built-in ones. Needs ``msgfmt`` (GNU gettext) on the PATH.
"""

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "pebble" / "tools")]

from pbpack import ResourcePack  # noqa: E402

# A pack lists the catalog followed by one entry per extended system font
FONT_ENTRIES = 29


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("po", type=Path)
    parser.add_argument("pbl", type=Path)
    args = parser.parse_args()

    catalog = subprocess.run(
        ["msgfmt", "-c", "-o", "-", str(args.po)], check=True, stdout=subprocess.PIPE
    ).stdout

    pack = ResourcePack(is_system=False)
    pack.add_resource(catalog)
    for _ in range(FONT_ENTRIES):
        pack.add_resource(b"")
    with args.pbl.open("wb") as f:
        pack.serialize(f)


if __name__ == "__main__":
    main()
