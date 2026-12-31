# Firestarter protocol tests

Read `README.md` for the commands and the layers, `docs/METHOD.md` for the
rules, and `docs/EXTEND.md` before you add a chip, a shield or a programmer.

- Expected results come from datasheets and schematics only, never from a
  firmware. Never change a model or a test to make a firmware pass.
- Cite the datasheet file and page of each value.
- The tests check signals, not voltages. Do not add voltage values to `chips/`.
- `chips/` and `protocols/` know no board, no firmware and no protocol number.
  Special cases of the hardware belong in `shields/`, those of the firmware in
  `adapters/firestarter/`.
- Comments say what the code does and why. They have no history and no issue
  numbers. Use short sentences (ASD-STE100).
- Run `./ptest selftest` before each commit. After a change in `chips/`,
  `socket/`, `shields/` or `protocols/`, also run `./ptest all` and compare the
  report with the one from before.
- `./ptest all` tests the firmware at `../firestarter_fw`. Give `--fw PATH` for
  another checkout. CI runs only `./ptest selftest`. The manual `firmware.yml`
  workflow runs the tests on a branch, tag or commit of `firestarter_fw`.
- `adapters/firestarter/rows.h` is not datasheet data. It is a hand copy of
  the rows of `firestarter_app/firestarter/data/chip_database.json` that the
  host sends for the baseline chips. No CI compares the two:
  `tools/check_protocol_rows.py` in the meta repository does. When the app
  database changes the row of a baseline chip, change it here too.
