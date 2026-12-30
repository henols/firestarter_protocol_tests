#!/usr/bin/env python3
"""Checks that each cited datasheet is in datasheets/, and that each file there
is cited and has a line in Index.csv."""

import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHEETS = ROOT / "datasheets"
CODE = ("chips", "socket", "shields", "protocols", "harness", "adapters", "selftest")
CITATION = re.compile(r"[\w./+-]*\w\.(?:pdf|kicad_sch)\b", re.I)
# Schematics that are in other repositories (shields/shields.h names them).
ELSEWHERE = {"document/rurp_schematics_rev1.pdf"}


def main() -> int:
    present = {p.relative_to(SHEETS).as_posix() for p in SHEETS.rglob("*") if p.is_file()}
    present -= {"README.md", "Index.csv"}
    cited, errors = set(), []
    for directory in CODE:
        for path in sorted((ROOT / directory).rglob("*")):
            if path.suffix not in (".h", ".cpp"):
                continue
            for name in sorted(set(CITATION.findall(path.read_text())) - ELSEWHERE):
                cited.add(name)
                if name not in present:
                    errors.append(f"{path.relative_to(ROOT)}: cites {name}, which is not in datasheets/")
    errors += [f"datasheets/{name}: no file cites it" for name in sorted(present - cited)]
    with (SHEETS / "Index.csv").open(newline="") as handle:
        listed = [row["File"] for row in csv.DictReader(handle)]
    errors += [f"datasheets/Index.csv: {name} is not listed once" for name in sorted(present) if listed.count(name) != 1]
    errors += [f"datasheets/Index.csv: {name} does not exist" for name in sorted(set(listed) - present)]
    if errors:
        print("\n".join(errors))
        return 1
    print(f"each of the {len(present)} datasheets is cited, and each citation has its file")
    return 0


if __name__ == "__main__":
    sys.exit(main())
