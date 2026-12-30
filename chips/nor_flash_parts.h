/*
 * The baseline NOR flash parts, for the
 * model of nor_flash.h. Each value cites its datasheet page. A page is the page of
 * the PDF. The PDFs are in datasheets/ of henols/firestarter_app. A path that
 * starts with Memory_Datasheets/ is a path below that directory.
 */

#pragma once

#include <string.h>

#include <algorithm>
#include <initializer_list>
#include <vector>

#include "nor_flash.h"

namespace ds {

/* AM29F040B.pdf p.7 Table 2: eight 64 KB sectors, A18-A16. */
static const uint32_t kNorSectors8x64K[] = {0x00000, 0x10000, 0x20000, 0x30000,
                                            0x40000, 0x50000, 0x60000, 0x70000};

/* AM29F002B.pdf p.10 Table 2, top boot block: SA0-SA2 64 KB, SA3 32 KB, SA4
 * and SA5 8 KB, SA6 16 KB. */
static const uint32_t kNorSectors002BT[] = {0x00000, 0x10000, 0x20000, 0x30000, 0x38000, 0x3A000, 0x3C000};

/* SST39SF0x0A.pdf p.5: uniform 4 KB sectors (AMS-A12). */
inline const std::vector<uint32_t>& nor_sectors_sst_4k() {
    static const std::vector<uint32_t> starts = [] {
        std::vector<uint32_t> v(128);
        for (uint32_t i = 0; i < v.size(); i++) {
            v[i] = i * 0x1000;
        }
        return v;
    }();
    return starts;
}

/* ------------------------------------------------------------------------
 * The truth tables (truth_table.h), copied row by row from the mode table of
 * each datasheet ("Device Bus Operations", "Operating Modes") and its
 * hardware autoselect table. The parts have no CS2 and no VPP pin: those
 * columns are X. The aux column is RESET# (NorSpec::reset_pin); it is X
 * on a part without the pin. A row that sets A1, A6, A8 or other address
 * pins runs at the addresses of NorSpec::truth_address.
 *
 * The Reset row (RESET# L, the other pins X) is STANDBY: the part ignores
 * all reads and writes while RESET# is low and its outputs are off
 * (AM29F002B.pdf p.10). Write Inhibit and Program Inhibit ("High-Z/DOUT")
 * are WRITE_INHIBIT. A row that the datasheet gives after a command (the
 * software ID, the verify after the protect without 12 V) has its bus
 * writes in NorSpec::truth_setup.
 *
 * Rows that the checker cannot run are left out, each with a comment:
 *   - RESET#, /CE or /WE at VID: the levels of the check do not include that.
 * ---------------------------------------------------------------------- */

/* One row of a NOR truth table: /CE, /OE, /WE, A9, A0 and RESET#. */
inline TruthRow nor_row(const char* name, T ce, T oe, T we, T a9, T a0, T rst, Mode mode,
                        Pulse pulse = Pulse::NONE) {
    return {name, ce, oe, we, T::X, T::X, a9, a0, rst, mode, pulse};
}

/* AM29F040B.pdf p.6 Table 1 Device Bus Operations and p.8 Table 3 Autoselect
 * Codes (High Voltage Method). */
inline TruthTable nor_tt_am29f040b() {
    return {"AM29F040B.pdf p.6 Table 1 Device Bus Operations, p.8 Table 3 Autoselect Codes",
            {
                nor_row("Read", T::L, T::L, T::H, T::X, T::X, T::X, Mode::READ),
                nor_row("Write", T::L, T::H, T::L, T::X, T::X, T::X, Mode::WRITE),
                /* CE# at VCC +- 0.5 V */
                nor_row("CMOS Standby", T::H, T::X, T::X, T::X, T::X, T::X, Mode::STANDBY),
                nor_row("TTL Standby", T::H, T::X, T::X, T::X, T::X, T::X, Mode::STANDBY),
                nor_row("Output Disable", T::L, T::H, T::H, T::X, T::X, T::X, Mode::OUTPUT_DISABLE),
                /* Table 3 has no CE#, OE#, WE# columns: the read levels of
                 * Table 1. A6 VIL, A1 VIL. */
                nor_row("Manufacturer ID: AMD", T::L, T::L, T::H, T::HV, T::L, T::X, Mode::ID),
                nor_row("Device ID: Am29F040B", T::L, T::L, T::H, T::HV, T::H, T::X, Mode::ID),
                /* A6 VIL, A1 VIH; 00h: the sector is not protected */
                nor_row("Sector Protection Verification", T::L, T::L, T::H, T::HV, T::L, T::X, Mode::ID),
            }};
}

/* AM29F002B.pdf p.9 Table 1 and p.11 Table 4, top boot. rst: RESET# H, or X
 * on the Am29F002NB ("n/a Am29F002NB"). */
inline TruthTable nor_tt_am29f002bt(T rst) {
    TruthTable t = {"AM29F002B.pdf p.9 Table 1 Device Bus Operations, p.11 Table 4 Autoselect Codes",
            {
                nor_row("Read", T::L, T::L, T::H, T::X, T::X, rst, Mode::READ),
                nor_row("Write", T::L, T::H, T::L, T::X, T::X, rst, Mode::WRITE),
                /* CE# at VCC +- 0.5 V */
                nor_row("CMOS Standby", T::H, T::X, T::X, T::X, T::X, rst, Mode::STANDBY),
                nor_row("TTL Standby", T::H, T::X, T::X, T::X, T::X, rst, Mode::STANDBY),
                nor_row("Output Disable", T::L, T::H, T::H, T::X, T::X, rst, Mode::OUTPUT_DISABLE),
                /* Not here: "Temporary Sector Unprotect" (RESET# at VID).
                 * Table 4 has no RESET# column: rst as in the Read row. A6 L,
                 * A1 L. */
                nor_row("Manufacturer ID: AMD", T::L, T::L, T::H, T::HV, T::L, rst, Mode::ID),
                /* The Bottom Boot Block row (34h) is the Am29F002BB. */
                nor_row("Device ID (Top Boot Block)", T::L, T::L, T::H, T::HV, T::H, rst, Mode::ID),
                /* SA, A6 L, A1 H */
                nor_row("Sector Protection Verification", T::L, T::L, T::H, T::HV, T::L, rst, Mode::ID),
            }};
    if (rst != T::X) {
        t.rows.push_back(nor_row("Reset (n/a on Am29F002NB)", T::X, T::X, T::X, T::X, T::X, T::L, Mode::STANDBY));
    }
    return t;
}

/* SST39SF0x0A.pdf p.8 Table 4-1 Operation Modes Selection. Program, Erase
 * and the software ID entry are bus write cycles of the command sequences
 * of Table 4-2. */
inline TruthTable nor_tt_sst39sf() {
    return {"SST39SF0x0A.pdf p.8 Table 4-1 Operation Modes Selection",
            {
                nor_row("Read", T::L, T::L, T::H, T::X, T::X, T::X, Mode::READ),
                nor_row("Program", T::L, T::H, T::L, T::X, T::X, T::X, Mode::WRITE),
                nor_row("Erase", T::L, T::H, T::L, T::X, T::X, T::X, Mode::WRITE),
                nor_row("Standby", T::H, T::X, T::X, T::X, T::X, T::X, Mode::STANDBY),
                nor_row("Write Inhibit", T::X, T::L, T::X, T::X, T::X, T::X, Mode::WRITE_INHIBIT),
                nor_row("Write Inhibit", T::X, T::X, T::H, T::X, T::X, T::X, Mode::WRITE_INHIBIT),
                nor_row("Product Identification Software Mode", T::L, T::H, T::L, T::X, T::X, T::X, Mode::WRITE),
            }};
}

/* The DIP pinouts are the generated PINOUT_<id>() functions (pinouts.h).
 * A part whose datasheet has no DIP package has no pinout (cite nullptr). */

/* AM29F040B.pdf: AMD 21445 Rev. B+2, April 1998. */
inline const NorSpec& am29f040b() {
    static NorSpec s = [] {
        NorSpec e{};
        e.part = "Am29F040B";
        e.truth_ids = {{0x0, 0x01}, {0x1, 0xA4}, {0x2, 0x00}};
        e.truth = nor_tt_am29f040b();
        e.pinout = PINOUT_AM29F040B();
        e.truth_address = {{"Sector Protection Verification", 0x2}};
        e.cite_cmd = "AM29F040B.pdf p.12 Table 4";
        e.cite_status = "AM29F040B.pdf p.13 Figure 3";
        e.cite_erase = "AM29F040B.pdf p.10-11";
        e.cite_program = "AM29F040B.pdf p.9";
        e.cite_id = "AM29F040B.pdf p.7-9";
        e.size = 0x80000;
        e.cmd_mask = 0x7FF;            /* p.12 note 4: A18-A11 don't care */
        e.unlock1 = 0x555;
        e.unlock2 = 0x2AA;
        e.sector_starts = kNorSectors8x64K;
        e.sector_count = 8;
        e.manufacturer_id = 0x01;      /* p.8 Table 3 */
        e.device_id = 0xA4;
        e.has_dq5 = true;
        e.has_dq3 = true;
        e.has_dq2 = true;
        e.va_status = true;            /* p.13 Figure 3 note 1, p.16 Table 5 note 1, p.23 Figure 12 */
        e.program_us = 300;            /* p.25: byte program max */
        e.program_max_us = 300;
        e.sector_erase_us = 8000000ULL;   /* p.25: max 8 s */
        e.chip_erase_us = 8000000ULL;     /* p.25: typ 8 s (max 64 s) */
        e.erase_window_us = 50;        /* p.10 */
        e.suspend_us = 20;             /* p.11 */
        e.protected_program_us = 2;    /* p.13 */
        e.protected_erase_us = 100;
        e.has_vid = true;                /* p.7 (p.6 12.0 +-0.5 V; p.18 10.5-12.5 V) */
        e.oe_vid = true;
        return e;
    }();
    return s;
}

/* AM29F002B.pdf: AMD 21527 Rev. D, November 2000 (PDF p.1 is a cover page). */
inline const NorSpec& am29f002bt() {
    static NorSpec s = [] {
        NorSpec e = am29f040b();
        e.part = "Am29F002BT";
        e.truth_ids = {{0x0, 0x01}, {0x1, 0xB0}, {0x2, 0x00}};
        e.truth = nor_tt_am29f002bt(T::H);
        e.pinout = PINOUT_AM29F002BT();
        e.truth_address = {{"Sector Protection Verification", 0x2}};
        e.cite_cmd = "AM29F002B.pdf p.17 Table 5";
        e.cite_status = "AM29F002B.pdf p.18 Figure 4";
        e.cite_erase = "AM29F002B.pdf p.14-16";
        e.cite_program = "AM29F002B.pdf p.14";
        e.cite_id = "AM29F002B.pdf p.11-13";
        e.size = 0x40000;
        e.cmd_mask = 0x7FF;            /* p.17 note 4: A17-A11 don't care */
        e.sector_starts = kNorSectors002BT;
        e.sector_count = 7;
        e.device_id = 0xB0;            /* p.11 Table 4: top boot */
        e.sector_erase_us = 8000000ULL;   /* p.35: max 8 s */
        e.chip_erase_us = 7000000ULL;     /* p.35: typ 7 s, the max is blank */
        e.has_vid = true;                /* p.23-24 */
        e.oe_vid = true;
        e.cite_reset = "AM29F002B.pdf p.10";
        e.reset_pin = 1;               /* p.6: RESET# is pin 1 (NC on the Am29F002NB) */
        return e;
    }();
    return s;
}

/* SST39SF0x0A.pdf: Microchip DS20005022D. */
inline const NorSpec& sst39sf040() {
    static NorSpec s = [] {
        NorSpec e{};
        e.part = "SST39SF040";
        e.truth_ids = {};
        e.truth = nor_tt_sst39sf();
        e.pinout = PINOUT_SST39SF040();
        e.truth_address = {};
        e.cite_cmd = "SST39SF0x0A.pdf p.8 Table 4-2";
        e.cite_status = "SST39SF0x0A.pdf p.6 3.6";
        e.cite_erase = "SST39SF0x0A.pdf p.5";
        e.cite_program = "SST39SF0x0A.pdf p.5";
        e.cite_id = "SST39SF0x0A.pdf p.8 Table 4-2 note 5";
        e.size = 0x80000;
        e.cmd_mask = 0x7FFF;           /* p.8 note 1: A14-A0 */
        e.unlock1 = 0x5555;
        e.unlock2 = 0x2AAA;
        e.sector_starts = nor_sectors_sst_4k().data();
        e.sector_count = 128;
        e.manufacturer_id = 0xBF;      /* p.6 Table 3-1 */
        e.device_id = 0xB7;
        e.sst_id = true;
        e.lock_query = NOR_LQ_NONE;    /* p.8 Table 4-2: no protect query */
        e.must_be_erased = true;       /* p.5 */
        e.program_us = 20;             /* p.1, p.5 (p.11 TBP 10 us) */
        e.program_max_us = 20;
        e.sector_erase_us = 25000;     /* p.11 TSE */
        e.chip_erase_us = 100000;      /* p.11 TSCE */
        e.outputs_settle_us = 1;       /* p.6 3.6 */
        e.t_pur_us = 100;
        e.t_puw_us = 100;
        e.cite_pu = "SST39SF0x0A.pdf p.10 TPU-READ, TPU-WRITE";
        return e;
    }();
    return s;
}

/* SST39SF010A, SST39SF020A (SST39SF0x0A.pdf): the 1 Mbit and 2 Mbit parts of
 * the same document. 4 KB sectors (p.1), device codes B5H, B6H (p.6 Table
 * 3-1), pin 1 NC, pin 30 NC on the SST39SF010A (p.3 Figure 2-1). */
inline const NorSpec& sst39sf010a() {
    static NorSpec s = [] {
        NorSpec e = sst39sf040();
        e.part = "SST39SF010A";
        e.pinout = PINOUT_SST39SF010A();
        e.size = 0x20000;
        e.sector_count = 32;
        e.device_id = 0xB5;
        return e;
    }();
    return s;
}

/* ---- The baseline parts of the family ------------------------------------ */

struct NorPart {
    const char* name;
    const NorSpec& (*spec)();
    int sector;            /* the sector of the sector erase test */
    uint64_t erase_max_us; /* the maximum chip erase time (0: the sheet gives none) */
    const char* erase_max_cite;
};

static const NorPart kNorParts[] = {
    {"SST39SF010A", sst39sf010a, 5, 100000ULL, "SST39SF0x0A.pdf p.11: TSCE max 100 ms"},
    {"AM29F002BT", am29f002bt, 4, 0, nullptr},
    {"SST39SF040", sst39sf040, 127, 100000ULL, "SST39SF0x0A.pdf p.11: TSCE max 100 ms"},
    {"AM29F040B", am29f040b, 2, 64000000ULL, "AM29F040B.pdf p.25: chip erase max 64 s"},
};

}  // namespace ds
