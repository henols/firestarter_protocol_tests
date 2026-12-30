/*
 * The baseline SRAM, NV SRAM and F-RAM parts (protocols 0x0E, 0x27, 0x28 and 0x29), for the
 * model of sram.h. Each value cites its datasheet page. A page is the page of
 * the PDF. The PDFs are in datasheets/ of henols/firestarter_app. A path that
 * starts with Memory_Datasheets/ is a path below that directory.
 *
 * Not in the datasheet, so not a rule: the time from VTP to the write
 * protection of the DS1245 (the model: none), and what a write in progress at
 * VTP does.
 *
 * Not modelled: the VCC slew rates (the socket changes VCC in one step) and
 * the F-RAM endurance.
 */

#pragma once

#include "sram.h"

namespace ds {

/* ------------------------------------------------------ truth tables */

/* Row helpers. The arguments are in the TruthRow order (/CE, then CS2,
 * then /OE, /WE), not in the column order of the datasheet. The pins that
 * the part does not have (CS2, VPP, the high voltage on A9, D/NV) are X. */
inline TruthRow sram_row(const char* name, T ce, T oe, T we, Mode mode, Pulse pulse = Pulse::NONE) {
    return {name, ce, oe, we, T::X, T::X, T::X, T::X, T::X, mode, pulse};
}

/* A part with a second select pin (CS2, E2): cs2 is its level. */
inline TruthRow sram_row2(const char* name, T ce, T cs2, T oe, T we, Mode mode) {
    return {name, ce, oe, we, cs2, T::X, T::X, T::X, T::X, mode, Pulse::NONE};
}

/* The Dallas DS12xx data sheets have no truth table. p.2 READ MODE: "a
 * read cycle whenever WE is inactive (high) and CE and OE are active
 * (low)". p.2 WRITE MODE: "a write cycle whenever the WE and CE signals
 * are active (low)"; OE "should be kept inactive (high)", and with OE low
 * "WE will disable the outputs": OE is X. */
inline TruthTable ds12_truth(const char* cite) {
    return {cite,
            {
                sram_row("READ MODE", T::L, T::L, T::H, Mode::READ),
                sram_row("WRITE MODE", T::L, T::X, T::L, Mode::WRITE),
            }};
}

/* ---------------------------------------------------- volatile SRAM */

/* Memory_Datasheets/01/HM6116.pdf (Hitachi databook pp.64-68, a scan).
 * p.1: 2048 x 8, 24-pin DIP, pins as the 6116. p.2 Truth Table: CS H not
 * selected; CS L, OE L, WE H read; CS L, WE L write with OE H or L.
 * Absolute maximum: any pin -0.5 to +7.0 V. VCC 4.5-5.5 V. p.3, p.5: the
 * write cycle (tAS 20 ns, tWR) and "a write occurs during the overlap (tWP)
 * of a low CS and a low WE". p.5: data retention VDR 2.0 V (L version). */
inline const SramSpec& hm6116() {
    static SramSpec s = [] {
        SramSpec e = sram_spec();
        e.part = "HM6116";
        e.cite_write = "Memory_Datasheets/01/HM6116.pdf p.5";
        e.size = 0x800;
        e.retention = true;
        e.cite_vdr = "Memory_Datasheets/01/HM6116.pdf p.5";
        /* The pins in the p.1 drawing (a 300 dpi scan) cannot be read. */
        e.pinout = PINOUT_HM6116();
        /* p.2 Truth Table (CS, OE, WE). */
        e.truth = {"Memory_Datasheets/01/HM6116.pdf p.2 Truth Table",
                   {
                       sram_row("Not Selected", T::H, T::X, T::X, Mode::STANDBY),
                       sram_row("Read", T::L, T::L, T::H, Mode::READ),
                       sram_row("Write", T::L, T::H, T::L, Mode::WRITE),
                       sram_row("Write", T::L, T::L, T::L, Mode::WRITE),
                   }};
        return e;
    }();
    return s;
}

/* Memory_Datasheets/38/HM62256B.pdf (ADE-203-135F Rev. 6.0). p.2: 28-pin
 * DIP, the 62256 pins. p.5: the function table (CS H standby; WE L, CS L
 * write with OE H or L), VCC -0.5 to +7.0 V absolute, VCC 4.5-5.5 V. p.8
 * note 3: "Address must be valid prior to or simultaneously with CS going
 * low"; note 4: the write is the overlap of a low CS and a low WE. p.12:
 * VDR 2.0 V. */
inline const SramSpec& hm62256b() {
    static SramSpec s = [] {
        SramSpec e = sram_spec();
        e.part = "HM62256B";
        e.cite_write = "Memory_Datasheets/38/HM62256B.pdf p.8 notes 3-4";
        e.size = 0x8000;
        e.retention = true;
        e.cite_vdr = "Memory_Datasheets/38/HM62256B.pdf p.12";
        e.pinout = PINOUT_HM62256B();
        /* p.5 Operation Table (WE, CS, OE). */
        e.truth = {"Memory_Datasheets/38/HM62256B.pdf p.5 Operation Table",
                   {
                       sram_row("Standby", T::H, T::X, T::X, Mode::STANDBY),
                       sram_row("Output disable", T::L, T::H, T::H, Mode::OUTPUT_DISABLE),
                       sram_row("Read", T::L, T::L, T::H, Mode::READ),
                       sram_row("Write", T::L, T::H, T::L, Mode::WRITE),
                       sram_row("Write", T::L, T::L, T::L, Mode::WRITE),
                   }};
        return e;
    }();
    return s;
}

/* Memory_Datasheets/03/HM628128D.pdf (ADE-203-996 Rev. 0.0). p.3: 32-pin
 * DIP, CS2 (active high) on pin 30. p.5: the operation table, VCC -0.5 to
 * +7.0 V absolute, VCC 4.5-5.5 V. p.8 note 4: the write is the overlap of
 * a low CS1, a high CS2 and a low WE. p.12: VDR 2.0 V. */
inline const SramSpec& hm628128d() {
    static SramSpec s = [] {
        SramSpec e = sram_spec();
        e.part = "HM628128D";
        e.cite_write = "Memory_Datasheets/03/HM628128D.pdf p.8 note 4";
        e.size = 0x20000;
        e.retention = true;
        e.cite_vdr = "Memory_Datasheets/03/HM628128D.pdf p.12";
        e.pinout = PINOUT_HM628128D();
        /* p.5 Operation Table (CS1, CS2, WE, OE), as printed: the second
         * and the third Standby rows are both CS1 L, CS2 L. */
        e.truth = {"Memory_Datasheets/03/HM628128D.pdf p.5 Operation Table",
                   {
                       sram_row2("Standby", T::H, T::H, T::X, T::X, Mode::STANDBY),
                       sram_row2("Standby", T::L, T::L, T::X, T::X, Mode::STANDBY),
                       sram_row2("Standby", T::L, T::L, T::X, T::X, Mode::STANDBY),
                       sram_row2("Read", T::L, T::H, T::L, T::H, Mode::READ),
                       sram_row2("Write", T::L, T::H, T::H, T::L, Mode::WRITE),
                       sram_row2("Write", T::L, T::H, T::L, T::L, Mode::WRITE),
                       sram_row2("Output disable", T::L, T::H, T::H, T::H, Mode::OUTPUT_DISABLE),
                   }};
        return e;
    }();
    return s;
}

/* -------------------------------------------- Dallas NV SRAM (DS12xx) */

/* An NV SRAM spec: the write and the power-fail pages. */
inline SramSpec nv_sram(const char* part, uint32_t size, uint32_t trec_us, const char* cite_write,
                        const char* cite_pf) {
    SramSpec e = sram_spec();
    e.part = part;
    e.size = size;
    e.cite_write = cite_write;
    e.power_fail = true;
    e.trec_us = trec_us;
    e.cite_pf = cite_pf;
    return e;
}

#define DS_NV(fn, part, size, trec, cw, cp, pins)               \
    inline const SramSpec& fn() {                               \
        static SramSpec s = [] {                                \
            SramSpec e = nv_sram(part, size, trec, cw, cp);     \
            e.truth = ds12_truth(cw " READ MODE, WRITE MODE"); \
            e.pinout = pins();                                  \
            return e;                                           \
        }();                                                    \
        return s;                                               \
    }

/* Memory_Datasheets/02/DS1245Y-AB.pdf (111899). p.2: 131,072 x 8; the
 * write starts at the later fall of CE or WE; "All address inputs must be
 * kept valid throughout the write cycle"; AB "write protects by 4.5
 * volts", Y "by 4.25 volts". p.3: AB VCC 4.75-5.25 V, VTP 4.50-4.75 V; Y
 * VCC 4.5-5.5 V, VTP 4.25-4.5 V. p.8: tREC 2-125
 * ms. p.1: pin 30 is NC (no CS2). */
DS_NV(ds1245ab, "DS1245AB", 0x20000, 125000, "Memory_Datasheets/02/DS1245Y-AB.pdf p.2",
      "Memory_Datasheets/02/DS1245Y-AB.pdf p.2, p.3, p.8", PINOUT_DS1245AB)

#undef DS_NV

/* -------------------------------------------------------- Ramtron F-RAM */

/* Memory_Datasheets/40/FM1608.pdf (28 June 2001) and
 * Memory_Datasheets/40/FM1808.pdf (Nov. 2001). p.2: "Address changes that occur after /CE goes low will be
 * ignored until the next falling edge occurs". p.3: the /CE- and
 * /WE-controlled writes (as the FM16W08). p.4: "a maximum /CE low time".
 * p.6 (FM1608): "The memory will not block access at any VDD level". p.7:
 * VDD 4.5-5.5 V; FM1608 any pin -0.5 V to VDD+0.5 (no VDD rating); FM1808
 * VDD -1.0 to +7.0 V, VIN -1.0 V to VDD+1.0 V. p.8: tCA max 10,000 ns;
 * note 1: below 4.0 V, VDD must go to 0 V (+0.1 V) for 1.0 us. */
/* FM1608.pdf p.2 and FM1808.pdf p.2 Functional Truth Table (/CE, /WE,
 * /OE). "Latch Address" is the fall of /CE ("!") with /WE and /OE X. The
 * cycle after the fall is the one that the other rows give: a write with
 * /WE L (Write: L L X), a read with /WE H and /OE L (Read: L H L), and with
 * /OE H the DQ pins are tri-stated (p.2 /OE pin description). The printed
 * row (X on /WE and /OE) has no single mode. Also the Read and Write rows
 * cover its levels and take precedence (truth_table.h), and they do not
 * pulse /CE: the cycles that start at the fall of /CE would not run. */
inline TruthTable fram_truth(const char* cite) {
    return {cite,
            {
                sram_row("Standby/Precharge", T::H, T::X, T::X, Mode::STANDBY),
                sram_row("Latch Address (/WE L)", T::L, T::X, T::L, Mode::WRITE, Pulse::CE),
                sram_row("Latch Address (/WE H, /OE L)", T::L, T::L, T::H, Mode::READ, Pulse::CE),
                sram_row("Latch Address (/WE H, /OE H)", T::L, T::H, T::H, Mode::OUTPUT_DISABLE, Pulse::CE),
                sram_row("Read", T::L, T::L, T::H, Mode::READ),
                sram_row("Write", T::L, T::X, T::L, Mode::WRITE),
            }};
}

inline SramSpec fram(const char* part, uint32_t size) {
    SramSpec e = sram_spec();
    e.part = part;
    e.size = size;
    e.latch_address = true;
    e.ce_low_max_us = 10;
    e.power_off_us = 1;
    return e;
}
inline const SramSpec& fm1608() {
    static SramSpec s = [] {
        SramSpec e = fram("FM1608", 0x2000);
        e.cite_write = "Memory_Datasheets/40/FM1608.pdf p.2-3";
        e.cite_ce_low = "Memory_Datasheets/40/FM1608.pdf p.4, p.8";
        e.cite_power_cycle = "Memory_Datasheets/40/FM1608.pdf p.8";
        e.truth = fram_truth("Memory_Datasheets/40/FM1608.pdf p.2 Functional Truth Table");
        e.pinout = PINOUT_FM1608();
        return e;
    }();
    return s;
}

/* ---- The baseline parts of the family ------------------------------------ */

struct SramPart {
    const char* name;
    const SramSpec& (*spec)();
};

static const SramPart kSramParts[] = {
    {"HM6116", hm6116},
    {"FM1608", fm1608},
    {"HM62256B", hm62256b},
    {"HM628128D", hm628128d},
    {"DS1245AB", ds1245ab},
};

}  // namespace ds
