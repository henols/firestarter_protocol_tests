# Method

## Rules

- A datasheet rule is a hard rule. Do not change a test or a model to make a
  firmware pass.
- Each value in `chips/` cites its datasheet file and page. A citation is a
  path below `datasheets/`.
- When a model and the truth table of the datasheet differ, the model is wrong.
- A test cannot switch a rule off, and there is no list of known failures.

## What runs

`ptest` compiles the real handlers of the firmware checkout for the computer.
The adapter replaces only the board functions below them. The shield register
code of the firmware is under test, so it is the real one.

One command goes through the parts in this order:

1. The test asks the programmer for an operation on a chip, by name.
2. The adapter finds the database row and calls the handler.
3. The handler writes the latches and the control pins of the virtual shield.
4. The shield gives the level of each socket pin.
5. The socket finds the pins of the chip with the pinout of its datasheet. A
   wrong pin map in the database thus gives wrong data.
6. The model checks each signal change and answers a read.
7. The test compares the memory of the chip and the result of the command with
   the expected ones.

## Voltages

The tests check signals, not voltages. Each voltage is always correct.

A pin of a chip has one of three states: `LOGIC_LOW`, `LOGIC_HIGH` and
`HIGH_VOLTAGE`. `HIGH_VOLTAGE` is the voltage that the datasheet gives for that
pin in that mode: VPP, VPPH, VPE, VID, VH or VHH.

The RURP shield can make a high voltage in two ways: VPP through a drop
resistor, and VPE without it. The firmware can use VPE as VPP to reach a higher
voltage. For the chip there is no difference. `RurpBoard::put_rail()` is the
only place that knows the two ways, and it gives `HIGH_VOLTAGE` for both.

The models still check on which pin the high voltage is, when it comes and
goes, and that no pin gets it that must not have it.

### The route of the VPP pin

The shield checks the route before it translates it. With Q0 (VPE_TO_VPP) on,
270k is in parallel with the upper resistor of the feedback divider of the
regulator, so the rail is lower: at most about 17.6 V with the pot at its
maximum (the Rev 2.1 and Rev 2.3 schematics). One Rev 2.0 shield measured
17.38 V. When the VPP pin of the part has the rail with Q0 on, and the command
needs more than 17.5 V, `RurpBoard` records the rule `vpp_route`: the VPP pin
must get VPE, with Q0 off. The rule is a failure, never a limit, because the
firmware chooses the route. It applies to the VPP pin only (pin 1 or G/VPP),
not to A9 or to /OE as a route of VID or VH. The chip cannot see this rule: it
gets `HIGH_VOLTAGE` on both routes.

The tests cannot find a wrong voltage. They cannot find that a shield has one
rail for two pins that need different voltages at the same time.

## Time

The clock is virtual. The delays of the firmware advance it, and each read of
the data bus takes 1 us. Code takes no time. So the clock is always earlier
than the time on a real board:

- The models can check each minimum time: a pulse width, a setup time, a hold
  time, a recovery time.
- They cannot check a maximum time that depends on the speed of the
  microcontroller, such as the byte-load time of a page write.

### Simulated time

A timed run gives an estimate of the time on a real board. It is a statistic
for the report. It never changes the state of a test, and the states come
only from the run without costs.

- One timed build for each MCU board. It compiles the firmware with the
  options of that board that change the code path or the waits: the buffer
  size, the default read strobe, the streamed read, the latch write of the
  board, the serial port on the data bus (`adapters/firestarter/CMakeLists.txt`).
- Each board function that the adapter supplies adds the cost of its
  primitive to the clock (`adapters/firestarter/perf.h`).
- Each call of a firmware function adds its self cost. The firmware sources
  are compiled with `-finstrument-functions`. The compiler also instruments
  a function where it is inlined, so the count follows the source, not the
  inlining of the host compiler. The cost table has the name of the function
  as key.
- The costs move the clock. A poll loop therefore makes as many polls as on
  the board.
- The explicit waits keep their nominal time: the delays, and 1 us for each
  read of the data bus.
- The chip models use the datasheet maximum of each program and erase time.
  A real part is often faster, so a poll can end earlier on the bench.
- A function that runs at least once per byte and has no cost, and each
  primitive that runs and has no cost, add no time. The report lists them.

The report gives the microseconds per byte of the command with the most bytes
in the read tests and in the write tests. A timed run can also break a rule
that the run without costs keeps, for example a maximum pulse width. The
report lists these runs. They show where the speed of a board can matter.

## Limits of a shield

A chip reports only which signal is wrong. The board decides if any firmware
can give the right one (`Board::limit()`). There are two such cases now:

- On Rev 2.x, VPP on pin 1 of a 32-pin EPROM cannot be at VCC while A9 has
  the high voltage for the identifier (`id_vpp`).
- On every revision, /PGM is a Q output of a 74HC573 latch (U3 or U4). To
  change /PGM, the firmware drives the new latch byte on D0..D7 and strobes
  the latch. D0..D7 are also the data pins of the part. The latch outputs do
  not drive the data pins. Thus each /PGM edge while /CE is low changes the
  data pins. A pulse that must begin on /PGM (/CE low tCES before /PGM
  falls) or end on /PGM (/CE rises after /PGM) cannot keep tDS and tDH. Both
  checks have the key `tCES`, and `tCES` is a limit. `tDS` and `tDH` stay
  failures. The schematic of each profile shows the shared net:
  `document/rurp_schematics_rev1.pdf` of henols/firestarter_fw (Rev 0/1),
  `datasheets/Memory_Datasheets/07/RURP_Rev2.1.kicad_sch` (Rev 2.0/2.1) and
  `datasheets/Memory_Datasheets/07/RURP_Rev2.3.kicad_sch` (Rev 2.2/2.3).
  Only the Rev 2.x netlists show U3 Q6 on socket pin 29. The Rev 0/1
  schematic does not show that link, so the U3 route on Rev 0/1 is inferred.
  The limit does not cover two pulse kinds:
  - a pulse of an overlap part (`pgm_overlap`, key `tCES_overlap`). A
    firmware can begin it on /CE, with /PGM already low before /CE falls.
    Then /PGM does not change while /CE is low, and the latch byte does not
    touch the data pins;
  - an erase pulse with the address and data pins at X (`erase_pins_any`,
    key `tCES_pins_any`). The data pins are don't-care in that row, so the
    chip does not check tDS, and a firmware can begin the pulse on /PGM.

A test that breaks only such rules is LIMITED.

A part ignores a pulse that breaks some of its rules (tCES, tPW, the erase
pins): the model then changes no cell, and the violation records it
(`Violation::ignored_pulse`). When the part ignored a pulse because of a
limit, the result of the programmer and the data in the part are wrong too.
These outcome checks (`result`, `data`, `outside_range`, `next_read`) then
follow from the limit, and the test is LIMITED. This applies only when no
other rule broke: one failure of a rule that a firmware can meet keeps the
test at FAIL.

## Shields

| Profile | Boards | Differences |
|---|---|---|
| `rev0-1` | Rev 0, Rev 1 | A16 and the drop resistor share Q0. Jumpers give VCC. |
| `rev2.0-2.1` | Rev 2.0, Rev 2.1 | A17 and A13 switch VCC of 28-pin and 24-pin chips. VPP reaches socket pins 1, 3 and 24. |
| `rev2.2-2.3` | Rev 2.2, Rev 2.3 | As Rev 2.0, and VPP also reaches socket pin 25 (the VPP pin of a 2716). |

The firmware refuses each operation with a high voltage on Rev 0. The profile
`rev0-1` therefore runs the firmware as Rev 1.

## Self-tests

`./ptest selftest` runs these checks with no firmware:

- The layers are separate (`tools/check_layers.py`).
- Each rule that a baseline chip can break has a negative self-test
  (`tools/check_rules.py`). The rules of features that no baseline chip has are
  in a list there.
- Each row of the truth table of each chip runs through its model.
- A correct waveform breaks no rule.
- The bench adapter reads each chip.
