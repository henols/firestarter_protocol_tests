# Firestarter protocol tests

These tests check a programmer firmware from outside. A datasheet model of a
chip sits in a virtual socket on a virtual shield. The real protocol handlers
of the firmware run against it, and the model reports each datasheet rule that
they break.

The expected results come from datasheets and schematics only. They never come
from the firmware.

```
./ptest all                     every operation of every protocol, on every shield
./ptest 0x07                    every operation of one protocol
./ptest 0x07 write              one operation of one protocol
./ptest list                    the tests, without running them
./ptest selftest                the tests of the test bench itself
./ptest calibrate               the bench calls of an MCU board, simulated against measured
```

Options: `--fw PATH` (the firmware checkout, default `../firestarter_fw`),
`--shield rev0-1|rev2.0-2.1|rev2.2-2.3`, `--chip NAME`, `--out DIR`.
For the simulated time: `--no-perf` (no timed runs), `--perf-board
micropetal|leonardo|uno|uno328pb` (one MCU board only), `--perf-baseline
FILE` (an older `report.json`: show the change of the simulated time).

You need Python 3.9 or newer and a C++17 compiler (g++ or clang). If `cmake` is
not installed, `ptest` gets it into `build/tools`.

## The result

The console shows one row for each protocol and operation, and one column for
each shield. The details are in `report/report.md` and `report/report.json`:
the firmware commit, and for each failure the rule, the datasheet page, the
expected and the actual behaviour, the time, the last bus cycles and the source
file of the handler.

| State | Meaning |
|---|---|
| PASS | No rule is broken, and the data and the result are right. |
| FAIL | The firmware breaks a datasheet rule or gives a wrong result. |
| LIMITED | The only broken rules are rules that no firmware can meet on this shield, and a wrong result comes only from a pulse that the part ignored because of such a rule. The report gives the reason. |
| UNSUPPORTED | The test cannot run on this shield, for example because no route brings VPP to the pin. |

The exit code is 0 with no failure, 1 with a failure, and 2 when the tests
cannot run. There is no list of ignored failures.

## The simulated time

The read and write tests run once more for each MCU board (micropetal,
leonardo, uno, uno328pb). Each timed run compiles the firmware with the
options of that board, and adds the cost of each board primitive and each
firmware call to the virtual clock. The section "Simulated time" of
`report/report.md` gives the simulated microseconds per written byte and per
read byte, and the parts: board primitives, firmware calls and explicit
waits. It also lists each hot function and each primitive that has no cost.

The simulated time is a statistic. It never changes the state of a test: the
states come only from the run without costs. Each board has one cost table in
`adapters/firestarter/mcu/`. A table without bench measurements is marked
"uncalibrated" in the report. [docs/METHOD.md](docs/METHOD.md) tells how the
estimate works.

## The parts

Each part has its own directory and knows only the parts that the table names.
`tools/check_layers.py` checks this.

| Directory | Content | Knows |
|---|---|---|
| `chips/` | The datasheet models, specs and pinouts. No board, no firmware, no protocol number. | the chip interface |
| `socket/` | The virtual socket: it turns the levels on 32 pins into the signals of the chip. | nothing |
| `protocols/` | The tests of each chip family: what an operation must do. | `chips/`, `harness/` |
| `harness/` | The test runner, and the interface to a programmer. | `socket/` |
| `shields/` | The RURP shield in its three electrical profiles. | `socket/` |
| `adapters/firestarter/` | `firestarter_fw` on the RURP shield, with its database rows. | `harness/`, `shields/` |
| `adapters/bench/` | A small second programmer with its own board. It proves that the tests need no Firestarter part. | `harness/` |
| `datasheets/` | The datasheets and schematics that the code cites. | |
| `selftest/` | The tests of the models, the socket and the shield. | |

The chips check signals, not voltages: a pin is low, high, or at its high
voltage. The shield translates the VPP and VPE routes to that one signal.
[docs/METHOD.md](docs/METHOD.md) gives the reasons and the limits.

## Chips

31 baseline chips cover the protocols, the packages and the typical sizes:

| Protocol | Chips |
|---|---|
| 0x05 | AT29C256, AT29C010A, W29C020C, AT29C040A |
| 0x06 | SST39SF010A, AM29F002BT, SST39SF040, AM29F040B |
| 0x07 | 2764A, M5L2764K, AM27C256, M27C512, W27C512 |
| 0x08 | M27C1001, W27C020, AM27C040, M27C801 |
| 0x0B | 2716, 2732A |
| 0x0D | AT28C16, AT28C64B, X2864A, AT28C256, AT28C010 |
| 0x0E | DS1245AB |
| 0x10 | P28F010, P28F001BX-T |
| 0x27, 0x28, 0x29 | HM6116, FM1608, HM62256B, HM628128D |

[docs/EXTEND.md](docs/EXTEND.md) tells how to add a chip, a shield or another
programmer.
