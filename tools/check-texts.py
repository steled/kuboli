#!/usr/bin/env python3
"""Every text the child or the parents see comes from the text table (ADR 0005, 2026-11-05):
firmware/components/texts/texts.def. This finds text literals elsewhere in the shown code.

    check-texts.py [FILE ...]     default: the files below; exit 1 with a list of findings

A literal with two letters in a row counts as text, unless its line is a trace or log line or a
file, task or storage name. A comment "not shown" exempts its statement, up to the next ";"
(names only the console sees, also tables and expressions over several lines).
The admin page and the diagnosis screen (firmware/main) stay German and are not checked.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
FILES = sorted((ROOT / "firmware/components/ui").glob("*.c")) + [
    ROOT / "firmware/components/fwupdate/fwupdate.c",
    ROOT / "firmware/main/update.c",
]
# moving to the table file by file (2026-11-05); empty once all are done
PENDING = {"ui_parents.c"}
LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
TEXT = re.compile(r"[A-Za-zÄÖÜäöüß]{2}")
NOT_TEXT = re.compile(
    r"\b(trace|nl_off)\(|ESP_LOG[A-Z]|LV_LOG|#include|\bTAG\b|#define (NVS_NS|KEY_)|fopen\(|"
    r"strcasecmp\(|xTaskCreate\("
)
MARK = "not shown"


def strip_comments(text):
    """Comments out, line breaks kept (so line numbers stay); "not shown" stays visible."""
    def keep(m):
        c = m.group(0)
        mark = f" {MARK} " if MARK in c else ""
        return mark + "\n" * c.count("\n")
    return re.sub(r"/\*.*?\*/|//[^\n]*", keep, text, flags=re.S)


def findings(path):
    lines = strip_comments(path.read_text(encoding="utf-8")).split("\n")
    exempt = False  # inside a statement marked "not shown"
    for no, line in enumerate(lines, 1):
        exempt = exempt or MARK in line
        if exempt:
            exempt = ";" not in line.split(MARK, 1)[-1] if MARK in line else ";" not in line
            continue
        if NOT_TEXT.search(line):
            continue
        for m in LITERAL.finditer(line):
            if TEXT.search(m.group(1)):
                yield no, m.group(0)


def main(argv):
    files = [pathlib.Path(a) for a in argv] or [f for f in FILES if f.name not in PENDING]
    found = 0
    for path in files:
        for no, lit in findings(path):
            found += 1
            try:
                name = path.resolve().relative_to(ROOT)
            except ValueError:
                name = path
            print(f"{name}:{no}: text outside the table: {lit}")
    if found:
        print(f"check-texts: {found} text(s) outside firmware/components/texts/texts.def")
        return 1
    print(f"check-texts: {len(files)} files, all texts from the table")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
