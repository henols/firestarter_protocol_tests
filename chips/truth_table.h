/*
 * The truth table (mode table, operating modes, bus operations) of a part, as
 * its datasheet prints it, for the self-test that drives each row through the
 * model of the part.
 *
 * The truth table is the ground truth of the protocol tests. A test
 * checks the data in both directions: after a write the part holds the
 * bytes that the caller sent, and after a read the caller has the bytes that the
 * part holds. These two checks find a wrong pin map, a wrong select line or a
 * wrong mode only when the model decodes its pins as the datasheet does. So:
 *   - Each row is copied from the datasheet table, with its page and table in
 *     TruthTable::cite. No row comes from the model or from a programmer.
 *   - When the model and the table differ, the model gets the fix.
 *
 * A row gives the level of each pin and the mode of the part:
 *   L, H      VIL, VIH
 *   HV        the high voltage of the pin (VPP, VPE, VID, VHH, VH)
 *   X         don't care: the check runs the row with L and with H
 *   pulse     the pin that the datasheet draws as a pulse. The check holds it
 *             at the other logic level, gives the pulse (TruthAdapter::
 *             pulse_us), and puts the other level back.
 *   vcc       H (the default) or L: VCC off, for a row that the datasheet gives
 *             with VCC below its operating level.
 *
 * An X of a row covers each level, so it can also cover the levels of a more
 * specific row of the same table (for example "Program Inhibit: X X VIH"
 * covers the Read row). A combination that a row with fewer X also covers is
 * checked as that row, not as the general one.
 */

#pragma once

#include <vector>

#include "../socket/chip.h"

namespace ds {

/* The level of a pin in a truth-table row. */
enum class T : uint8_t { L, H, HV, X };

enum class Mode : uint8_t {
    READ,            /* the part drives the cell on D0..D7 */
    OUTPUT_DISABLE,  /* selected, outputs off */
    STANDBY,         /* not selected */
    WRITE,           /* a bus write cycle: a stored byte or a command write */
    PROGRAM,         /* a program pulse */
    PROGRAM_INHIBIT, /* program voltage on, no pulse reaches the part */
    VERIFY,          /* program-verify: the part drives the cell */
    ID,              /* the identifier: the part drives the ID code */
    ERASE,           /* an erase by pin levels (for example /OE at VH) */
    NOT_ALLOWED,     /* the datasheet forbids the row: the model records a rule */
    WRITE_INHIBIT,   /* no write; the datasheet gives no I/O state ("-"), so the
                        outputs are not checked */
};

/* The pin that the datasheet draws as a pulse in a row. */
enum class Pulse : uint8_t { NONE, CE, OE, WE };

struct TruthRow {
    const char* name; /* the mode name as the datasheet prints it */
    T ce;             /* /CE (or CS1, /E, CE/PGM) */
    T oe;             /* /OE (or /G, OE/VPP: then VPP is the high level) */
    T we;             /* /WE or /PGM; X for a part without one */
    T cs2;            /* the second select pin (CS2, E2) on TruthAdapter::cs2_pin */
    T vpp;            /* the VPP pin; for VPP on /OE use the oe column */
    T a9;             /* A9: L, H, or HV for the identifier (VID, VH) */
    T a0;             /* A0, for the identifier rows */
    T aux;            /* one other pin of the part on TruthAdapter::aux_line (D/NV) */
    Mode mode;
    Pulse pulse;
    T vcc = T::H; /* L: VCC off (below VPFD or VDR) */
};

struct TruthTable {
    const char* cite; /* "file p.N Table name" */
    std::vector<TruthRow> rows;
};

}  // namespace ds
