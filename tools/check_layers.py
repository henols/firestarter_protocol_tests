#!/usr/bin/env python3
"""Checks that the layers of the tests stay separate.

Each directory may include only the directories below it. A chip knows no
board, no programmer and no protocol number; a protocol test names no chip; a
board names no chip; only an adapter knows a firmware.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# directory -> the directories (or single files) that it may include
ALLOWED = {
    "socket": set(),
    "chips": {"socket/chip.h", "socket/pinout.h"},
    "harness": {"socket"},
    "protocols": {"chips", "harness", "socket"},
    "shields": {"socket"},
    "adapters": {"harness", "shields", "socket"},
    "selftest": {"chips", "shields", "socket", "harness/patterns.h"},
}
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
# The words that show that a file knows more than its layer may know.
FOREIGN = {
    "socket": r"\b(shields?|RURP|Firestarter|Rev ?[0-2]\.?[0-9x]?)\b",
    "chips": r"\b(shields?|RURP|Firestarter|firmware|the host|bus line|Rev 2\.x|protocol 0x\w\w)\b",
    "harness": r"\b(RURP|Firestarter|Rev 2\.x)\b",
    "protocols": r"\b(shields?|RURP|Firestarter|firmware|the host|Rev 2\.x|protocol 0x\w\w)\b",
}


def chip_names() -> set[str]:
    """The names of the baseline parts in the part tables of chips/."""
    names = set()
    for path in (ROOT / "chips").glob("*_parts.h"):
        for table in re.findall(r"static const \w+ k\w+Parts\[\] = \{(.*?)\n\};", path.read_text(), re.S):
            names |= set(re.findall(r'^\s*\{"([^"]+)"', table, re.M))
    return names


def main() -> int:
    errors = []
    chips = chip_names()
    if len(chips) < 25:
        errors.append(f"found only {len(chips)} chip names in chips/*_parts.h")
    for layer, allowed in ALLOWED.items():
        for path in sorted((ROOT / layer).rglob("*")):
            if path.suffix not in (".h", ".cpp"):
                continue
            name = path.relative_to(ROOT)
            text = path.read_text()
            for include in INCLUDE.findall(text):
                target = (path.parent / include).resolve()
                if not target.is_file():
                    if layer != "adapters":  # an adapter includes the headers of its firmware
                        errors.append(f"{name}: includes {include}, which is not in this repository")
                    continue
                other = target.relative_to(ROOT)
                same = other.parts[0] == layer and (layer != "adapters" or other.parts[1] == name.parts[1])
                if not same and not {other.parts[0], other.as_posix()} & allowed:
                    errors.append(f"{name}: must not include {other}")
            if layer in ("protocols", "harness", "shields", "socket"):
                errors += [f"{name}: names the chip {c}" for c in sorted(chips) if re.search(rf"\b{c}\b", text)]
            if layer in FOREIGN:
                errors += [f"{name}: {m[0]!r} does not belong in {layer}/"
                           for m in re.finditer(FOREIGN[layer], text, re.I)]
    print("\n".join(errors) or "the layers are separate")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
