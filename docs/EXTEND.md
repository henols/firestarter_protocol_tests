# How to extend the tests

## A chip in an existing family

1. Put the datasheet in `datasheets/`. In `chips/<family>_parts.h`, write the
   spec from it. Cite the path and the page of each value. Add the truth table.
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

## An MCU board

The simulated time has one cost table for each MCU board.

1. In `adapters/firestarter/mcu/<board>.h`, write the table: the board, the
   CPU, whether bench measurements calibrate it, and the source of the
   values. Give the cost of each primitive (`perf.h`) and the self cost of
   each firmware function that runs often. A cost of 0 is valid, for example
   for an inlined function. Write the source and the method in the comment
   of the table. An AVR board can include the shared AVR rows
   (`mcu/avr_calls.inc`, `mcu/atmega328_primitives.inc`) after its own.
2. In `adapters/firestarter/CMakeLists.txt`, set `MCU_OPTIONS_<board>`: the
   firmware options of the board (`platformio.ini` of the firmware) that
   change the code path or the waits. If an option needs a board function,
   supply it in `firestarter.cpp` as a primitive. CMake and `ptest` find the
   board from its table file.
3. Bench measurements go in `kBench`, with the calls of `calibrate.cpp`.
   `./ptest calibrate --perf-board <board>` prints the simulated time of each
   call next to the measured one. `calibrate.cpp --tree` prints the functions
   and primitives of each call, to find the self costs.
4. Run `./ptest all`. The section "Without a cost" of the report lists each
   hot function and primitive that the table does not have.

## Another programmer or firmware

Write a directory in `adapters/` with a class that has the interface
`Programmer` (`harness/programmer.h`):

- `boards()`: the hardware that it runs on.
- `supports()`: the chips that it knows.
- `run()`: one operation on the chip in the socket.

Link it with `protocol_suite` in CMake. `adapters/bench/bench.cpp` is a full
example in one file. No file in `chips/` or `protocols/` changes.
