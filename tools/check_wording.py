#!/usr/bin/env python3
"""Quality scenario Q4: no forbidden wording in anything the app can say.

Scans the text the app shows (string literals in ui/, vm/ and core/, plus
Cadence's own glossary) for the "never say" list of docs/arc42.md §8.7.
Comments are skipped: they may quote the rule itself.

Run from the repository root:  python tools/check_wording.py
Exit code 0 = clean, 1 = at least one hit.
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# arc42 §8.7. "0%" may only appear as "under 1%"-style text, never alone.
FORBIDDEN = [
    (re.compile(r"\bsafe\b", re.I), '"safe" (say nothing, or "lower chance - not zero")'),
    (re.compile(r"can[’']?t get pregnant|cannot get pregnant", re.I), '"can\'t get pregnant"'),
    (re.compile(r"\binfertile\b", re.I), '"infertile"'),
    (re.compile(r"\babnormal\b", re.I), '"abnormal" (describe what was seen)'),
    (re.compile(r"\byou have (pcos|pmdd|an?emia|endometriosis)\b", re.I), "a diagnosis"),
    (re.compile(r"(?<![\d.])0\s?%"), '"0%" (print "under 1%")'),
]

STRING = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
LINE_COMMENT = re.compile(r"//.*$")
BLOCK_COMMENT = re.compile(r"/\*.*?\*/", re.S)


def shown_strings(path: Path):
    """Yields (line number, text) for each string literal outside comments."""
    text = path.read_text(encoding="utf-8")
    # Keep line numbers stable: blank out block comments instead of cutting them.
    text = BLOCK_COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), text)
    for number, line in enumerate(text.splitlines(), start=1):
        # A "//" inside a string literal is not a comment.
        code = line
        outside = STRING.sub(lambda m: " " * len(m.group(0)), line)
        cut = LINE_COMMENT.search(outside)
        if cut:
            code = line[: cut.start()]
        for match in STRING.finditer(code):
            yield number, match.group(1)


def scan() -> list[str]:
    hits: list[str] = []
    files = sorted(
        [*ROOT.glob("ui/*.qml"), *ROOT.glob("vm/*.cpp"), *ROOT.glob("vm/*.h"),
         *ROOT.glob("core/*.cpp"), *ROOT.glob("services/*.cpp")]
    )
    for path in files:
        for number, text in shown_strings(path):
            for pattern, name in FORBIDDEN:
                if pattern.search(text):
                    hits.append(f"{path.relative_to(ROOT).as_posix()}:{number}: {name}: {text!r}")

    glossary = ROOT / "data" / "cadence-glossary.json"
    for entry in json.loads(glossary.read_text(encoding="utf-8")):
        for pattern, name in FORBIDDEN:
            if pattern.search(entry["definition"]):
                hits.append(f"{glossary.relative_to(ROOT)}: {entry['term']}: {name}")
    return hits


def main() -> int:
    hits = scan()
    for hit in hits:
        print(hit)
    if hits:
        print(f"\n{len(hits)} wording problem(s). See docs/arc42.md section 8.7.")
        return 1
    print("Wording check passed: nothing on the never-say list.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
