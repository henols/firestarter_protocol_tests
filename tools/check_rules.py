#!/usr/bin/env python3
"""Checks that each rule of the chip models has a negative self-test.

A rule that no baseline part can break is in UNUSED: its feature stays in the
model for a part that somebody adds later. Whoever adds the part removes the
rule from UNUSED and writes its self-test.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
UNUSED = {
    "eeprom28c.h": {"erase_pulse", "open_drain_driven", "t_dw", "t_wph", "t_wph2"},
    "eprom27.h": {"erase_final", "no_verify", "page_data", "preprogram", "tA9H", "tA9S", "tCEH", "tEVS", "tQXGL",
                  "verify_ce", "verify_vpp", "vpp_switch"},
    "intel28f.h": {"id_vpp_high", "tVCS", "tVPEL", "t_whwh2_max", "vpp_switch", "write_while_busy"},
    "nor_flash.h": {"command_during_erase", "cycle_gap", "no_sector_erase", "reset_wait"},
    "page_flash.h": {"id_entry_short", "t_blc"},
    "sram.h": {"dynamic_refresh", "oe_low_in_write", "open_drain_driven"},
}
RULE = re.compile(r'\b(?:rule|report_mode|before_power_up)\(((?:[^";]|"\w+" : )*)"(\w+)"')
CHOICE = re.compile(r'\? "(t\w+)" : "(t\w+)",')


def main() -> int:
    tests = "".join(p.read_text() for p in (ROOT / "selftest").glob("*"))
    errors, rules = [], 0
    for path in sorted((ROOT / "chips").glob("*.h")):
        text = path.read_text()
        keys = {m[2] for m in RULE.finditer(text)} | {k for m in CHOICE.finditer(text) for k in m.groups()}
        unused = UNUSED.get(path.name, set())
        rules += len(keys - unused)
        for k in sorted(keys - unused):
            if f'"{k}"' not in tests:
                errors.append(f"chips/{path.name}: the rule {k} has no negative test in selftest/")
        errors += [f"tools/check_rules.py: {path.name} has no rule {k}" for k in sorted(unused - keys)]
    print("\n".join(errors) or f"each of the {rules} rules has a negative test")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
