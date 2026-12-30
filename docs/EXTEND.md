# How to extend the tests

## A chip in an existing family

1. Put the datasheet in `datasheets/`, with a line in `Index.csv`. In
   `chips/<family>_parts.h`, write the spec from it. Cite the path and the page of
   each value. Add the truth table.
2. In `chips/pinouts.h`, add the pinout from the datasheet drawing.
3. Add the chip to the table at the end of `chips/<family>_parts.h`.
4. In `adapters/firestarter/rows.h`, add the row that the host sends for it.
5. Add its self-tests. Remove from `UNUSED` in `tools/check_rules.py` each rule
   that the chip can now break.
6. Run `./ptest selftest`, then `./ptest all --chip NAME`.

Without step 4, the chip has its self-tests and runs with the bench adapter
only.

## A shield revision

- If only the routes differ, add a row to `kShields` in `shields/shields.h`.
- If the hardware is different, write a class with the interface `Board`
  (`socket/board.h`). It gives the level of each socket pin, and calls
  `board_changed()` after each change.

## Another programmer or firmware

Write a directory in `adapters/` with a class that has the interface
`Programmer` (`harness/programmer.h`):

- `boards()`: the hardware that it runs on.
- `supports()`: the chips that it knows.
- `run()`: one operation on the chip in the socket.

Link it with `protocol_suite` in CMake. `adapters/bench/bench.cpp` is a full
example in one file. No file in `chips/` or `protocols/` changes.
