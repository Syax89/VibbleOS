#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0
"""Report screen names quoted in the VibbleOS docs that the watch no longer has.

The docs write what is on screen in italics, menu paths as *A > B > C*, in
English or Italian. A name is known when the firmware sources hold it as a
string, or when it is the Italian translation of such a string. Names that are
not watch strings (phone app buttons, emphasis, old names kept on purpose) go in
tools/check_doc_names.txt. History is not checked: a table column headed 1.0.0
and any sentence that mentions 1.0.0. Captions are not checked either.

A known name is not proof that it is where the text says it is.

    python3 tools/check_doc_names.py
"""

import argparse
import re
import sys
from pathlib import Path

SOURCES = ("pebble/apps/common", "pebble/apps/normal", "pebble/subsys", "subsys")
TRANSLATION = "pebble/lang/it_IT/it_IT.po"
ALLOWED = "tools/check_doc_names.txt"
# The 1.0.0 release notes keep the names that release had.
SKIPPED_DOCS = {"release-notes.md"}

C_TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\])*\'|"(?:\\.|[^"\\\n])*"', re.S)
ITALIC = re.compile(r"(?<![*\w\\])\*(?![*\s])([^*]+?)(?<![\s*])\*(?![*\w])")


def normalize(text):
    text = text.replace("\\n", " ").replace('\\"', '"').replace("…", "...")
    return " ".join(text.split())


def source_strings(root):
    strings = set()
    for top in SOURCES:
        for path in (root / top).rglob("*"):
            if path.suffix not in (".c", ".h", ".def"):
                continue
            code = path.read_text(encoding="utf-8", errors="replace")
            code = re.sub(r"PBL_LOG\w*\s*\(.*?\);", "", code, flags=re.S)
            parts, end = [], 0
            for match in C_TOKEN.finditer(code):
                token = match.group()
                if token.startswith(("//", "/*")):
                    continue
                # Adjacent literals are one string.
                if parts and (not token.startswith('"') or code[end : match.start()].strip()):
                    strings.add(normalize("".join(parts)))
                    parts = []
                if token.startswith('"'):
                    parts.append(token[1:-1])
                    end = match.end()
            if parts:
                strings.add(normalize("".join(parts)))
    return strings


def translations(path, strings):
    """Italian text of the entries whose English string is still in the sources."""
    found = set()
    for entry in path.read_text(encoding="utf-8").split("\n\n"):
        values = {}
        key = None
        for line in entry.splitlines():
            match = re.match(r'(msgid|msgstr|msgctxt|msgid_plural)?(?:\[\d\])?\s*"(.*)"$', line)
            if not match:
                continue
            key = match.group(1) or key
            values[key] = values.get(key, "") + match.group(2)
        if normalize(values.get("msgid", "")) in strings:
            found.add(normalize(values.get("msgstr", "")))
    return found


def read_allowed(path):
    """Names allowed everywhere, under None, and per document."""
    allowed = {None: set()}
    lines = path.read_text(encoding="utf-8").splitlines() if path.exists() else []
    for line in lines:
        if not line.strip() or line.startswith("#"):
            continue
        match = re.match(r"(\S+\.md):\s*(.+)", line)
        doc, name = match.groups() if match else (None, line)
        allowed.setdefault(doc, set()).add(normalize(name))
    return allowed


def blocks(path):
    """Yield (line number, text) for each paragraph, list item or table cell."""
    fenced = False
    start, buffer, old_column = 0, [], None
    lines = path.read_text(encoding="utf-8").splitlines() + [""]
    for number, line in enumerate(lines, 1):
        # Older sections of the changelog keep the names of their release.
        if path.name == "CHANGELOG.md" and line.startswith("## 1.0.0"):
            break
        # A quote marker starts the line; an indented ">" goes on with a menu path.
        stripped = (line.lstrip(">") if line.startswith(">") else line).strip()
        if stripped.startswith("```"):
            fenced = not fenced
            continue
        if fenced:
            continue
        table = stripped.startswith("|")
        if not stripped or table or re.match(r"([-+*]|\d+\.|#+)\s", stripped):
            if buffer:
                yield start, " ".join(buffer)
                buffer = []
        if not table:
            old_column = None
            if stripped:
                if not buffer:
                    start = number
                buffer.append(stripped)
            continue
        cells = [cell.strip() for cell in stripped.strip("|").split("|")]
        if "1.0.0" in cells:
            old_column = cells.index("1.0.0")
        for column, cell in enumerate(cells):
            if column != old_column:
                yield number, cell
    if buffer:
        yield start, " ".join(buffer)


def is_known(name, known, patterns):
    # Without the final punctuation, or an icon such as a padlock.
    for value in (name, name.rstrip(".,:;"), re.sub(r"[^\w.)%!?✓]+$", "", name)):
        if value in known or any(pattern.fullmatch(value) for pattern in patterns):
            return True
    # A row written without its state: "Gentle wake" for "Gentle wake: On".
    return any(string.startswith(name + ": ") for string in known)


def quoted_names(text):
    """The names in italics of one block of text."""
    text = re.sub(r"`[^`]*`|\*\*", "", text)
    for sentence in re.split(r"(?<=[.;!?])\s+(?=[A-Z*(])", text):
        if "1.0.0" in sentence:
            continue
        for span in ITALIC.findall(sentence):
            span = normalize(span)
            if span.endswith(".") and len(span.split()) > 4:
                continue  # a caption
            for name in re.split(r"\s*>\s*", span):
                # Screen names start with a capital or a digit; emphasis does not.
                if name[:1].isupper() or name[:1].isdigit():
                    yield name


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    root = parser.parse_args().root

    strings = source_strings(root)
    if not strings:
        sys.exit("no firmware sources found")
    known = strings | translations(root / TRANSLATION, strings)
    allowed = read_allowed(root / ALLOWED)
    # "Charge paused at %d%%" also covers "Charge paused at 80%".
    patterns = []
    for string in known:
        pieces = re.split(r"%[-+0-9.]*l*[sdiu]", string)
        if len(pieces) > 1 and len("".join(pieces).strip(" %")) >= 4:
            patterns.append(re.compile(".+?".join(re.escape(p.replace("%%", "%")) for p in pieces)))

    docs = [root / "README.md", root / "CHANGELOG.md"]
    docs += sorted(
        p for p in (root / "docs/vibbleos").glob("*.md") if p.name not in SKIPPED_DOCS
    )
    missing = []
    for doc in docs:
        relative = doc.relative_to(root).as_posix()
        ignored = allowed[None] | allowed.get(relative, set())
        for number, block in blocks(doc):
            for name in quoted_names(block):
                if name not in ignored and not is_known(name, known, patterns):
                    missing.append(f"{relative}:{number}: {name}")

    for line in missing:
        print(line)
    print(f"{len(missing)} unknown names", file=sys.stderr)
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
