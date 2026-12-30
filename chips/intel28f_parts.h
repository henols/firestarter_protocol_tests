/*
 * The baseline 12 V Intel flash parts, for the
 * model of intel28f.h. Each value cites its datasheet page. A page is the page of
 * the PDF. A path is a path below datasheets/.
 *
 * Not in the datasheet, so not a rule:
 *   28F001BX: the suspend latency (the model uses 20 us), B0H or D0H with no
 *   erase (ignored), a read of the suspended block (the stored bytes), the
 *   value of SR.2-SR.0 (0), and the effect of a command other than 70H and
 *   B0H during an erase (the rule command_while_busy).
 *   28F010: what a VPP fall does to a running operation (the model ends it),
 *   and the identifier with A9 at VID while VPP is high (Table 2 lists it
 *   only for VPPL; the model gives the codes).
 *
 * Not modelled: 28F001BX RP# at VHH, the ns timings of the write cycle, and the VPP rise and fall times.
 */

#pragma once

#include <deque>
#include <string>

#include "intel28f.h"

namespace ds {

/* ------------------------------------------------------------------------
 * The truth tables (truth_table.h, TruthRow: CE, OE, WE, CS2, VPP, A9, A0,
 * AUX). Each row is the bus operations table of the datasheet, in its
 * order. VPPL is a logic level: every datasheet of a table below gives it
 * as 0 V to 6.5 V or as at most VCC + 2 V, so VPPL is X (VIL and VIH),
 * except where a part comment says other. "A0" and "A9" in a Read or Write
 * row (any address) are X. A part with no CS2 or RP# pin has X there.
 * ------------------------------------------------------------------------ */

/* The Intel table of the 28F010 kind: VPP, A0, A9, CE#, OE#, WE#. Five
 * read-only rows at VPPL, four read/write rows at VPPH. */
inline TruthTable qp_intel_truth(const char* cite, const char* id_mfr, const char* id_dev, const char* write,
                                 T vppl) {
    return {cite,
            {
                {"Read", T::L, T::L, T::H, T::X, vppl, T::X, T::X, T::X, Mode::READ, Pulse::NONE},
                {"Output Disable", T::L, T::H, T::H, T::X, vppl, T::X, T::X, T::X, Mode::OUTPUT_DISABLE, Pulse::NONE},
                {"Standby", T::H, T::X, T::X, T::X, vppl, T::X, T::X, T::X, Mode::STANDBY, Pulse::NONE},
                {id_mfr, T::L, T::L, T::H, T::X, vppl, T::HV, T::L, T::X, Mode::ID, Pulse::NONE},
                {id_dev, T::L, T::L, T::H, T::X, vppl, T::HV, T::H, T::X, Mode::ID, Pulse::NONE},
                {"Read", T::L, T::L, T::H, T::X, T::HV, T::X, T::X, T::X, Mode::READ, Pulse::NONE},
                {"Output Disable", T::L, T::H, T::H, T::X, T::HV, T::X, T::X, T::X, Mode::OUTPUT_DISABLE, Pulse::NONE},
                {"Standby", T::H, T::X, T::X, T::X, T::HV, T::X, T::X, T::X, Mode::STANDBY, Pulse::NONE},
                /* A command write (Table 3). */
                {write, T::L, T::H, T::L, T::X, T::HV, T::X, T::X, T::X, Mode::WRITE, Pulse::NONE},
            }};
}

/* The table of the 28F001BX kind: RP# (AUX), CE#, OE#, WE#, A9, A0, VPP.
 * The datasheet gives VPP X as "VPPL or VPPH" (28F001BX p.12 note 2,
 * CAT28F001P p.7 note 1). X runs VIL and VIH only, so each row with VPP X
 * comes again with VPP at VPPH. The Mode list has no deep power-down: it is
 * STANDBY (High Z, no write). The names and the order are the 28F001BX
 * ones, or the CAT28F001P ones with cat. */
inline TruthTable wsm_truth(const char* cite, bool cat) {
    std::vector<TruthRow> rows;
    const T vpps[] = {T::X, T::HV};
    for (T v : vpps) {
        const TruthRow read = {"Read", T::L, T::L, T::H, T::X, v, T::X, T::X, T::H, Mode::READ, Pulse::NONE};
        const TruthRow od = {"Output Disable", T::L, T::H, T::H, T::X, v, T::X, T::X, T::H, Mode::OUTPUT_DISABLE,
                             Pulse::NONE};
        const TruthRow sb = {"Standby", T::H, T::X, T::X, T::X, v, T::X, T::X, T::H, Mode::STANDBY, Pulse::NONE};
        const TruthRow dpd = {"Deep Power Down", T::X, T::X, T::X, T::X, v, T::X, T::X, T::L, Mode::STANDBY,
                              Pulse::NONE};
        const TruthRow mfr = {cat ? "Signature (MFG)" : "Intelligent Identifier (Mfr)", T::L, T::L, T::H, T::X, v,
                              T::HV, T::L, T::H, Mode::ID, Pulse::NONE};
        const TruthRow dev = {cat ? "Signature (Device)" : "Intelligent Identifier (Device)", T::L, T::L, T::H, T::X,
                              v, T::HV, T::H, T::H, Mode::ID, Pulse::NONE};
        /* A command write (Table 3; CAT28F001P p.7 Write Command Table). */
        const TruthRow wr = {cat ? "Write Cycle" : "Write", T::L, T::H, T::L, T::X, v, T::X, T::X, T::H, Mode::WRITE,
                             Pulse::NONE};
        if (cat) {
            rows.insert(rows.end(), {read, od, sb, mfr, dev, wr, dpd});
        } else {
            rows.insert(rows.end(), {read, od, sb, dpd, mfr, dev, wr});
        }
    }
    return {cite, rows};
}

/* ------------------------------------------------------------------------
 * The DIP pinouts (pinout.h), each copied pin by pin from the DIP drawing of
 * the datasheet of the part. The tokens: CE#, /CE, /E -> CE; OE#, /OE, /G
 * -> OE; WE#, /WE, /W -> WE; RP# -> RP; I/On, Qn, Dn -> DQn; VSS -> GND.
 * Memory_Datasheets/37/M28F201.pdf (PLCC32 and TSOP32 only) and Memory_Datasheets/37/M5M28F101AFP.pdf (SOP, PLCC and
 * TSOP only) have no DIP drawing: their specs have no pinout.
 * ------------------------------------------------------------------------ */

inline const Wsm28FSpec& p28f001bx_t() {
    static Wsm28FSpec s = [] {
        Wsm28FSpec e{};
        e.part = "28F001BX-T";
        e.size = 0x20000;
        e.top_boot = true;             /* p.11 Figure 6 */
        e.device_id = 0x94;            /* p.12 note 5 */
        e.program_us = 15;             /* p.31 tWHQV1 */
        /* p.32 10.7 typical: boot and parameter 2.1 s, main 3.8 s. The
         * maximum (14.9 s, 14.6 s, 20.9 s) is tested apart. */
        e.boot_erase_us = 2100000ULL;
        e.parameter_erase_us = 2100000ULL;
        e.main_erase_us = 3800000ULL;
        e.suspend_us = 20;             /* not in the datasheet */
        e.rp_pin = 30;                 /* p.8 Figure 2 */
        e.manufacturer_id = 0x89;      /* p.12 Table 2 */
        e.program_10h = false;         /* p.14 Table 3: 40H only */
        e.cite_sequence = "28F001BX.pdf p.17";
        e.cite_reserved = "28F001BX.pdf p.14 Table 3 note 5";
        e.cite_busy = "28F001BX.pdf p.14-17";
        e.cite_suspend = "28F001BX.pdf p.16";
        e.cite_vpp = "28F001BX.pdf p.17, p.26";
        e.cite_boot = "28F001BX.pdf p.18, p.26";
        e.cite_dc = "28F001BX.pdf p.25";
        e.cite_id = "28F001BX.pdf p.12 Table 2 note 4, p.13";
        /* p.12 Table 2. Note 4: A1-A8 and A10-A16 at VIL for the identifier. */
        e.truth = wsm_truth("28F001BX.pdf p.12 Table 2 28F001BX Bus Operations", false);
        e.pinout = PINOUT_P28F001BX_T();
        return e;
    }();
    return s;
}

inline const QuickPulse28FSpec& p28f010() {
    static QuickPulse28FSpec s = [] {
        QuickPulse28FSpec e{};
        e.part = "28F010";
        e.size = 0x20000;
        e.manufacturer_id = 0x89;      /* p.7 */
        e.device_id = 0xB4;
        e.t_whwh1_us = 10;             /* p.23 */
        e.t_whwh2_us = 9500;           /* p.23 */
        e.t_whgl_us = 6;               /* p.23 */
        e.max_program_pulses = 25;     /* p.11 Figure 5: PLSCNT = 25 */
        e.max_erase_pulses = 1000;     /* p.12 Figure 6: PLSCNT = 1000 */
        e.cite_cmd = "28F010.pdf p.8 Table 3";
        e.cite_ops = "28F010.pdf p.9-10";
        e.cite_program = "28F010.pdf p.11 Figure 5";
        e.cite_erase = "28F010.pdf p.10, p.12 Figure 6";
        e.cite_dc = "28F010.pdf p.15";
        e.cite_ac = "28F010.pdf p.23";
        e.cite_id = "28F010.pdf p.7 Table 2 note 2, p.8";
        /* p.7 Table 2; p.15 VPPL 0.00-6.5 V. Note 2: all other addresses low. */
        e.truth = qp_intel_truth("28F010.pdf p.7 Table 2 28F010 Bus Operations", "Intelligent Identifier (Mfr)",
                                 "Intelligent Identifier (Device)", "Write", T::X);
        e.pinout = PINOUT_P28F010();
        return e;
    }();
    return s;
}

/* Memory_Datasheets/25/MX26C2000B.pdf (Macronix, PM0765 rev 0.7, October
 * 2001, Advance Information). The 28F010 command set with VPP at VPPH: 25
 * program pulses of 10 us per byte, 100 ms erase pulses (at most 30) with no
 * 00H program first. VPPL is not given: the read tables have VPP = VCC
 * (p.11), so VPPL is VIH. */
inline const QuickPulse28FSpec& mx26c2000b() {
    static QuickPulse28FSpec s = [] {
        QuickPulse28FSpec e{};
        e.part = "MX26C2000B";
        e.size = 0x40000;
        e.manufacturer_id = 0xC2;      /* p.5 Table 1 */
        e.device_id = 0xC3;
        e.t_whwh1_us = 10;             /* p.12 */
        e.t_whwh2_us = 100000;         /* p.12 */
        e.t_whgl_us = 6;               /* p.12 */
        e.max_program_pulses = 25;     /* p.3, p.7 */
        e.max_erase_pulses = 30;       /* p.3, p.6, p.8 */
        e.id_vpp = ID_VPP_LOGIC;       /* p.5 Table 1: the identifier rows have VPP at VPPL */
        e.erase_no_preprogram = true;  /* p.3 */
        e.t_vpel_us = 1;               /* p.12 */
        e.t_vcs_us = 50;               /* p.11, p.12 */
        e.cite_cmd = "Memory_Datasheets/25/MX26C2000B.pdf p.13 Table 2";
        e.cite_ops = "Memory_Datasheets/25/MX26C2000B.pdf p.3, p.6";
        e.cite_program = "Memory_Datasheets/25/MX26C2000B.pdf p.3, p.7";
        e.cite_erase = "Memory_Datasheets/25/MX26C2000B.pdf p.3, p.6, p.8";
        e.cite_dc = "Memory_Datasheets/25/MX26C2000B.pdf p.4";
        e.cite_ac = "Memory_Datasheets/25/MX26C2000B.pdf p.12";
        e.cite_id = "Memory_Datasheets/25/MX26C2000B.pdf p.4, p.5";
        e.cite_id_vpp = "Memory_Datasheets/25/MX26C2000B.pdf p.5, p.11";
        e.truth = qp_intel_truth("Memory_Datasheets/25/MX26C2000B.pdf p.5 Table 1 Bus Operations",
                                 "Manufacturer Identification", "Device Identification", "Program", T::H);
        e.pinout = PINOUT_MX26C2000B();
        return e;
    }();
    return s;
}

/* ---- The baseline parts of the family ------------------------------------ */

/* No status register: the programmer verifies each byte. */
struct QuickPulsePart {
    const char* name;
    const QuickPulse28FSpec& (*spec)();
    uint16_t chip_id;
};

static const QuickPulsePart kQuickPulseParts[] = {
    {"P28F010", p28f010, 0x89B4},
    {"MX26C2000", mx26c2000b, 0xC2C3},
};

/* A status register, and a boot block that needs 12 V on RP#. */
struct StatusRegisterPart {
    const char* name;
    const Wsm28FSpec& (*spec)();
    uint16_t chip_id;
    uint32_t boot_block;          /* an address in the boot block */
    uint64_t block_erase_max_us;  /* the maximum time of a main block erase */
    const char* cite_write;
    const char* cite_vpp_low;
    const char* cite_program_error;
    const char* cite_boot_write;
    const char* cite_erase;
    const char* cite_block_erase_max;
};

static const StatusRegisterPart kStatusRegisterParts[] = {
    {"P28F001BX_T", p28f001bx_t, 0x8994, 0x1E000, 20900000ULL,
     "28F001BX.pdf p.14 Table 3, p.19 Figure 8", "28F001BX.pdf p.16 Table 4: SR.3 = VPP low",
     "28F001BX.pdf p.19 Figure 8: SR.4 = byte program error",
     "28F001BX.pdf p.12 note 8, p.18: SR.4 must fail the write", "28F001BX.pdf p.20 Figure 9, p.11 Figure 7",
     "28F001BX.pdf p.32: main block erase max 20.9 s"},
};

}  // namespace ds
