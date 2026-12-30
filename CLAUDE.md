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
