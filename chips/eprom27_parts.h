/*
 * The baseline EPROM parts (protocols 0x07, 0x08 and 0x0B), for the
 * model of eprom27.h. Each value cites its datasheet page. A page is the page of
 * the PDF. A path is a path below datasheets/.
 */

#pragma once

#include "eprom27.h"

namespace ds {

/* The truth tables (EpromSpec::truth, truth_table.h). Each row has the pin
 * levels of the datasheet table: /CE, /OE (or G/VPP, OE/VPP), /PGM, VPP, A9
 * and A0. The parts have no CS2 and no aux pin. A pin that the table does not
 * show, or that the part does not have, is X. For VPP on /OE the VPP level is
 * in the /OE column and the VPP column is X. */
namespace tt27 {
constexpr T L = T::L;    /* VIL */
constexpr T H = T::H;    /* VIH, VCC, +5 V */
constexpr T X = T::X;    /* don't care */
constexpr T HV = T::HV; /* the high voltage of the pin (VPP, VPE, VID, VH) */

inline TruthRow row(const char* name, T ce, T oe, T pgm, T vpp, T a9, T a0, Mode mode, Pulse pulse = Pulse::NONE) {
    return TruthRow{name, ce, oe, pgm, X, vpp, a9, a0, X, mode, pulse};
}
}  // namespace tt27

/* M27C512.pdf (ST, Rev 3, May 2007). */
inline const EpromSpec& m27c512() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "M27C512";
        e.size = 0x10000;
        e.kind = CE_LOW;
        e.vpp_on_oe = true;
        e.cite_modes = "M27C512.pdf p.5 Table 3";
        e.cite_flow = "M27C512.pdf p.7 Figure 4";
        e.cite_dc = "M27C512.pdf p.14 Table 11";
        e.cite_ac = "M27C512.pdf p.16 Table 13";
        e.cite_read = "M27C512.pdf p.13 Table 10";
        e.cite_vcc_seq = "M27C512.pdf p.16 Table 13 note 2";
        e.cite_id = "M27C512.pdf p.8 2.9";
        e.cite_verify = "M27C512.pdf p.8 2.8";
        e.has_vid = true;                /* Table 11: VID 11.5-12.5 V */
        e.tpw_min_us = 95;               /* Table 13: tELEH 95-105 us */
        e.tpw_max_us = 105;
        e.t_as_us = 2;                   /* tAVEL */
        e.t_ds_us = 2;                   /* tQVEL */
        e.t_ah_us = 0;                   /* tEHAX */
        e.t_dh_us = 2;                   /* tEHQX */
        e.t_vps_us = 2;                  /* tVPHEL */
        e.t_vph_us = 2;                  /* tEHVPX */
        e.t_vr_us = 2;                   /* tVPLEL */
        e.t_acc_us = 1;                  /* Table 10: tAVQV 150 ns max (-15) */
        e.max_pulses = 25;               /* Figure 4: ++n = 25 -> FAIL */
        e.margin_mode = true;            /* Figure 4: SET / RESET MARGIN MODE */
        e.cite_margin = "M27C512.pdf p.14 Table 12, p.15 Figure 8";
        e.margin_select_bit = 8;         /* Figure 8: A8 high (note 1: 5 V) */
        e.margin_set_bit = 10;           /* Figure 8: A10 high SET, low RESET */
        e.t_a9h_vph_us = 2;              /* Table 12: tA9HVPH */
        e.t_vph_el_us = 2;               /* tVPHEL */
        e.t_a10_eh_us = 1;               /* tA10HEH, tA10LEH */
        e.t_exa10x_us = 1;               /* tEXA10X */
        e.t_exvpx_us = 2;                /* tEXVPX */
        e.t_vpxa9x_us = 2;               /* tVPXA9X */
        e.final_check = true;            /* Figure 4: CHECK ALL BYTES at VCC 6 V */
        e.id_other_lines_low = true;     /* 2.9: all other address lines at VIL */
        e.manufacturer_id = 0x20;        /* p.5 Table 4 */
        e.device_id = 0x3D;
        using namespace tt27;
        e.truth = {"M27C512.pdf p.5 Table 3, Table 4",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                       row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                       /* Table 4: A0 VIL */
                       row("Electronic Signature, Manufacturer's Code", L, L, X, X, HV, L, Mode::ID),
                       /* Table 4: A0 VIH */
                       row("Electronic Signature, Device Code", L, L, X, X, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_M27C512(); /* 25-28 */
        return e;
    }();
    return s;
}

/* M27C1001.pdf (ST). */
inline const EpromSpec& m27c1001() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "M27C1001";
        e.size = 0x20000;
        e.kind = PGM_LOW;
        e.vpp_on_oe = false;
        e.cite_modes = "M27C1001.pdf p.8 Table 2";
        e.cite_flow = "M27C1001.pdf p.10 Figure 5";
        e.cite_dc = "M27C1001.pdf p.13 Table 6";
        e.cite_ac = "M27C1001.pdf p.17 Table 11";
        e.cite_read = "M27C1001.pdf p.16 Table 10";
        e.cite_vcc_seq = "M27C1001.pdf p.17 Table 11 note 1";
        e.cite_id = "M27C1001.pdf p.10 2.9";
        e.cite_verify = "M27C1001.pdf p.10 2.8";
        e.vpp_read_vss_ok = true;        /* Table 2: "VCC or VSS" */
        e.has_vid = true;                /* Table 6 */
        e.tpw_min_us = 95;               /* Table 11: tPLPH 95-105 us */
        e.tpw_max_us = 105;
        e.t_as_us = 2;                   /* tAVPL */
        e.t_ds_us = 2;                   /* tQVPL */
        e.t_ah_us = 0;
        e.t_dh_us = 2;                   /* tPHQX */
        e.t_vps_us = 2;                  /* tVPHPL */
        e.t_ces_us = 2;                  /* tELPL */
        e.t_acc_us = 1;                  /* Table 10: tAVQV 120 ns max */
        e.max_pulses = 25;               /* Figure 5 */
        e.verify_with_vpp = true;        /* 2.8: verify with VPP at 12.75 V, P at VIH */
        e.final_check = true;            /* Figure 5: CHECK ALL BYTES at 6 V and 4.2 V */
        e.id_other_lines_low = true;     /* 2.9 */
        e.id_vpp_at_vcc = true;          /* 2.9: VPP = VCC = 5 V */
        e.manufacturer_id = 0x20;        /* p.11 Table 3 */
        e.device_id = 0x05;
        using namespace tt27;
        /* VPP "VCC or VSS" is X (VIH or VIL). */
        e.truth = {"M27C1001.pdf p.8 Table 2, p.11 Table 3",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Program", L, H, L, HV, X, X, Mode::PROGRAM, Pulse::WE),
                       row("Verify", L, L, H, HV, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, X, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                       row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                       /* Table 3: A0 VIL */
                       row("Electronic Signature, Manufacturer's Code", L, L, H, H, HV, L, Mode::ID),
                       /* Table 3: A0 VIH */
                       row("Electronic Signature, Device Code", L, L, H, H, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_M27C1001(); /* 25-32 */
        return e;
    }();
    return s;
}

/* 2764A.pdf (Intel handbook extract). */
inline const EpromSpec& i2764a() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "2764A";
        e.size = 0x2000;
        e.kind = PGM_LOW;
        e.vpp_on_oe = false;
        e.cite_modes = "2764A.pdf p.4 Table 1";
        e.cite_flow = "2764A.pdf p.5, p.6 Figure 3";
        e.cite_dc = "2764A.pdf p.7";
        e.cite_ac = "2764A.pdf p.8, p.9 waveforms";
        e.cite_read = "2764A.pdf p.2";
        e.cite_vcc_seq = "2764A.pdf p.7 note 1";
        e.cite_id = "2764A.pdf p.5";
        e.cite_verify = "2764A.pdf p.5";
        e.has_vid = true;                /* p.7: VID 11.5-12.5 V */
        e.tpw_min_us = 950;              /* p.8: tPW 0.95-1.05 ms */
        e.tpw_max_us = 1050;
        e.t_as_us = 2;                   /* tAS */
        e.t_ds_us = 2;                   /* tDS */
        e.t_ah_us = 0;                   /* tAH */
        e.t_dh_us = 2;                   /* tDH */
        e.t_vps_us = 2;                  /* tVPS */
        e.t_oes_us = 2;                  /* tOES */
        e.t_ces_us = 2;                  /* p.9: CE low before the PGM pulse */
        e.t_acc_us = 1;                  /* p.2: tACC 450 ns max */
        e.max_pulses = 25;               /* p.5: up to 25 initial pulses */
        e.verify_with_vpp = true;        /* p.5: verify with PGM at VIH and Vpp at 12.5 V */
        e.read_needs_pgm_high = true;    /* Table 1: Read with PGM at VIH */
        e.overprogram_factor = 3;        /* p.5: one pulse of 3X ms */
        e.final_check = true;            /* Figure 3: Vcc = Vpp = 5 V, verify all bytes */
        e.id_other_lines_low = true;     /* p.5 */
        e.id_vpp_at_vcc = true;          /* Table 1: Vpp = Vcc */
        e.manufacturer_id = 0x89;        /* p.5 */
        e.device_id = 0x08;
        using namespace tt27;
        e.truth = {"2764A.pdf p.4 Table 1, p.5",
                   {
                       row("Read", L, L, H, H, X, X, Mode::READ),
                       row("Output Disable", L, H, H, H, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby", H, X, X, H, X, X, Mode::STANDBY),
                       row("Verify", L, L, H, HV, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, X, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                       /* p.5: A0 VIL */
                       row("inteligent Identifier, manufacturer", L, L, H, H, HV, L, Mode::ID),
                       /* p.5: A0 VIH */
                       row("inteligent Identifier, device", L, L, H, H, HV, H, Mode::ID),
                       row("inteligent Programming", L, H, L, HV, X, X, Mode::PROGRAM, Pulse::WE),
                   }};
        e.pinout = PINOUT_I2764A(); /* 25-28 */
        return e;
    }();
    return s;
}

/* 2716.pdf (Intel handbook extract). */
inline const EpromSpec& i2716() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "2716";
        e.size = 0x800;
        e.kind = CE_HIGH;
        e.vpp_on_oe = false;
        e.cite_modes = "2716.pdf p.2 Table 1";
        e.cite_flow = "2716.pdf p.2 Programming";
        e.cite_dc = "2716.pdf p.6";
        e.cite_ac = "2716.pdf p.6 A.C. Programming";
        e.cite_read = "2716.pdf p.3";
        e.cite_vcc_seq = "2716.pdf p.6 note 1";
        e.cite_id = "2716.pdf p.2 Table 1";
        e.cite_verify = "2716.pdf p.5 Verify";
        e.has_vid = false;               /* no identifier */
        e.tpw_min_us = 45000;            /* p.6: tPW 45-55 ms */
        e.tpw_max_us = 55000;
        e.t_as_us = 2;
        e.t_ds_us = 2;
        e.t_ah_us = 2;
        e.t_dh_us = 2;
        e.t_oes_us = 2;
        e.t_oeh_us = 2;
        e.t_acc_us = 1;                  /* p.3: tCE 650 ns max */
        e.max_pulses = 0;                /* p.2: one pulse per location, no algorithm */
        e.vpp_5v_outside_program = true; /* p.2: Vpp +5 V in the other three modes */
        using namespace tt27;
        /* No /PGM pin and no A9 column: X. */
        e.truth = {"2716.pdf p.2 Table 1",
                   {
                       row("Read", L, L, X, H, X, X, Mode::READ),
                       row("Output Disable", L, H, X, H, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby", H, X, X, H, X, X, Mode::STANDBY),
                       /* pulsed VIL to VIH */
                       row("Program", H, H, X, HV, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Verify", L, L, X, HV, X, X, Mode::VERIFY),
                       row("Program Inhibit", L, H, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                   }};
        /* The drawing names pin 18 CE (the mode table: CE/PGM). */
        e.pinout = PINOUT_I2716(); /* 17-24 */
        return e;
    }();
    return s;
}

/* 2732A.pdf (Intel handbook extract). */
inline const EpromSpec& i2732a() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "2732A";
        e.size = 0x1000;
        e.kind = CE_LOW;
        e.vpp_on_oe = true;
        e.cite_modes = "2732A.pdf p.4 Table 1";
        e.cite_flow = "2732A.pdf p.4 Programming";
        e.cite_dc = "2732A.pdf p.6";
        e.cite_ac = "2732A.pdf p.6 A.C. Programming";
        e.cite_read = "2732A.pdf p.2";
        e.cite_vcc_seq = "2732A.pdf p.2 note 1";
        e.cite_id = "2732A.pdf p.5";
        e.cite_verify = "2732A.pdf p.5 Verify";
        e.has_vid = true;                /* p.6: VID 11.5-12.5 V */
        e.tpw_min_us = 20000;            /* p.6: tPW 20-55 ms */
        e.tpw_max_us = 55000;
        e.t_as_us = 2;
        e.t_ds_us = 2;
        e.t_ah_us = 0;
        e.t_dh_us = 2;
        e.t_vps_us = 2;                  /* tOES: OE/Vpp setup */
        e.t_vph_us = 2;                  /* tOEH: OE/Vpp hold */
        e.t_vr_us = 2;                   /* tVR */
        e.t_acc_us = 1;                  /* p.2: tACC 450 ns max */
        e.max_pulses = 0;                /* p.4: one pulse per location */
        e.id_other_lines_low = true;     /* p.5 */
        e.manufacturer_id = 0x89;        /* p.5 */
        e.device_id = 0x01;
        using namespace tt27;
        e.truth = {"2732A.pdf p.4 Table 1, p.5",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                       /* p.4: a 50 ms active-low pulse on CE */
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                       /* p.5: A0 VIL */
                       row("inteligent Identifier, manufacturer", L, L, X, X, HV, L, Mode::ID),
                       /* p.5: A0 VIH */
                       row("inteligent Identifier, device", L, L, X, X, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_I2732A(); /* 17-24 */
        return e;
    }();
    return s;
}

/* The 24-pin 4K x 8 parts with VPP on OE (pin 20) and the program pulse on CE
 * (pin 18): one CE low pulse per location, no identifier. */
inline EpromSpec g2732(const char* part, uint64_t tpw_min_us, uint64_t tpw_max_us) {
    EpromSpec e{};
    e.part = part;
    e.size = 0x1000;
    e.kind = CE_LOW;
    e.vpp_on_oe = true;
    e.has_vid = false;
    e.tpw_min_us = tpw_min_us;
    e.tpw_max_us = tpw_max_us;
    e.t_as_us = 2;
    e.t_ds_us = 2;
    e.t_ah_us = 0;
    e.t_dh_us = 2;
    e.t_vps_us = 2;  /* tOES */
    e.t_vph_us = 2;  /* tOEH */
    e.t_vr_us = 2;   /* tVR */
    e.t_acc_us = 1;
    e.max_pulses = 0;
    return e;
}

/* Memory_Datasheets/47/M2732A_INTEL.pdf (Intel, military M2732A). The file
 * has no rule for the order of VCC and VPP. */
inline const EpromSpec& m2732a_intel() {
    static EpromSpec s = [] {
        EpromSpec e = g2732("M2732A", 45000, 55000); /* p.6: tPW 45-55 ms */
        e.cite_modes = "Memory_Datasheets/47/M2732A_INTEL.pdf p.4 Table 1";
        e.cite_flow = "Memory_Datasheets/47/M2732A_INTEL.pdf p.4 Programming";
        e.cite_dc = "Memory_Datasheets/47/M2732A_INTEL.pdf p.5";
        e.cite_ac = "Memory_Datasheets/47/M2732A_INTEL.pdf p.6 A.C. Programming Characteristics";
        e.cite_read = "Memory_Datasheets/47/M2732A_INTEL.pdf p.2"; /* tACC 450 ns max */
        e.cite_verify = "Memory_Datasheets/47/M2732A_INTEL.pdf p.5 Program Verify";
        using namespace tt27;
        e.truth = {"Memory_Datasheets/47/M2732A_INTEL.pdf p.4 Table 1",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", L, L, X, X, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                   }};
        e.pinout = PINOUT_M2732A_INTEL(); /* 17-24 */
        return e;
    }();
    return s;
}

/* Memory_Datasheets/47/M2732A_INTEL.pdf p.4: the programming of the M2732 is
 * the same as of the M2732A, except the level of the OE/VPP pulse. The
 * library has no M2732 programming sheet, so the signals are those of the
 * M2732A. */
inline const EpromSpec& m2732() {
    static EpromSpec s = [] {
        EpromSpec e = m2732a_intel();
        e.part = "M2732";
        return e;
    }();
    return s;
}

/* Memory_Datasheets/30/MBM2732.pdf (Fujitsu). */
inline const EpromSpec& mbm2732() {
    static EpromSpec s = [] {
        EpromSpec e = g2732("MBM2732", 45000, 55000); /* p.6: tPW 45-55 ms */
        e.cite_modes = "Memory_Datasheets/30/MBM2732.pdf p.3 Functions and Pin Connections";
        e.cite_flow = "Memory_Datasheets/30/MBM2732.pdf p.5";
        e.cite_dc = "Memory_Datasheets/30/MBM2732.pdf p.6";
        e.cite_ac = "Memory_Datasheets/30/MBM2732.pdf p.6 AC Characteristics, p.7";
        e.cite_read = "Memory_Datasheets/30/MBM2732.pdf p.4"; /* tACC 450 ns max */
        e.cite_vcc_seq = "Memory_Datasheets/30/MBM2732.pdf p.6 note 1";
        e.cite_verify = "Memory_Datasheets/30/MBM2732.pdf p.5";
        e.t_ah_vpp_held_us = 2;           /* p.7 note: waveform No. 2, tAH more than 2 us */
        e.vpp_switch = VPP_SWITCH_CE_LOW; /* p.6 note 2 */
        e.cite_vpp_switch = "Memory_Datasheets/30/MBM2732.pdf p.6 note 2";
        using namespace tt27;
        e.truth = {"Memory_Datasheets/30/MBM2732.pdf p.3 Functions and Pin Connections",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Stand By", H, X, X, X, X, X, Mode::STANDBY),
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", L, L, X, X, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                   }};
        e.pinout = PINOUT_MBM2732(); /* 17-24 */
        return e;
    }();
    return s;
}

/* Memory_Datasheets/47/MBM2732A.pdf (Fujitsu). */
inline const EpromSpec& mbm2732a() {
    static EpromSpec s = [] {
        EpromSpec e = g2732("MBM2732A", 45000, 55000); /* p.5: tPW 45-55 ms */
        e.cite_modes = "Memory_Datasheets/47/MBM2732A.pdf p.2 Functions and Pin Connections";
        e.cite_flow = "Memory_Datasheets/47/MBM2732A.pdf p.4";
        e.cite_dc = "Memory_Datasheets/47/MBM2732A.pdf p.5";
        e.cite_ac = "Memory_Datasheets/47/MBM2732A.pdf p.5 AC Characteristics, p.6";
        e.cite_read = "Memory_Datasheets/47/MBM2732A.pdf p.3"; /* tACC 350 ns max */
        e.cite_vcc_seq = "Memory_Datasheets/47/MBM2732A.pdf p.5 note 1";
        e.cite_verify = "Memory_Datasheets/47/MBM2732A.pdf p.2";
        e.t_ah_vpp_held_us = 2;           /* p.6 note: waveform No. 2, tAH more than 2 us */
        e.vpp_switch = VPP_SWITCH_CE_LOW; /* p.5 note 2 */
        e.cite_vpp_switch = "Memory_Datasheets/47/MBM2732A.pdf p.5 note 2";
        using namespace tt27;
        e.truth = {"Memory_Datasheets/47/MBM2732A.pdf p.2 Functions and Pin Connections",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Stand By", H, X, X, X, X, X, Mode::STANDBY),
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", L, L, X, X, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                   }};
        e.pinout = PINOUT_MBM2732A(); /* 17-24 */
        return e;
    }();
    return s;
}

/* Memory_Datasheets/47/NMC2732.pdf (National). The file has no rule for the
 * order of VCC and VPP. */
inline const EpromSpec& nmc2732() {
    static EpromSpec s = [] {
        EpromSpec e = g2732("NMC2732", 45000, 55000); /* p.4: tPW 45-55 ms */
        e.cite_modes = "Memory_Datasheets/47/NMC2732.pdf p.5 Table II";
        e.cite_flow = "Memory_Datasheets/47/NMC2732.pdf p.5 Programming";
        e.cite_dc = "Memory_Datasheets/47/NMC2732.pdf p.4 DC Characteristics";
        e.cite_ac = "Memory_Datasheets/47/NMC2732.pdf p.4 AC Characteristics";
        e.cite_read = "Memory_Datasheets/47/NMC2732.pdf p.2"; /* tACC 450 ns max */
        e.cite_verify = "Memory_Datasheets/47/NMC2732.pdf p.5 Program Verify";
        using namespace tt27;
        e.truth = {"Memory_Datasheets/47/NMC2732.pdf p.5 Table II",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", L, L, X, X, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                   }};
        e.pinout = PINOUT_NMC2732(); /* 17-24 */
        return e;
    }();
    return s;
}

/* Memory_Datasheets/47/NMC27C32.pdf (National). The NMC27C32 and the
 * NMC27C32H differ only in tPW (p.5). p.6 note 2 says that VCC "must not be
 * applied simultaneously or before VPP". That is opposite to the order of the
 * other 2732 sheets, so the model sets no order rule. */
inline EpromSpec nmc27c32_kind(const char* part, uint64_t tpw_min_us, uint64_t tpw_max_us) {
    EpromSpec e = g2732(part, tpw_min_us, tpw_max_us);
    e.cite_modes = "Memory_Datasheets/47/NMC27C32.pdf p.7 Table I";
    e.cite_flow = "Memory_Datasheets/47/NMC27C32.pdf p.6 Programming";
    e.cite_dc = "Memory_Datasheets/47/NMC27C32.pdf p.5 DC Programming Characteristics";
    e.cite_ac = "Memory_Datasheets/47/NMC27C32.pdf p.5 AC Programming Characteristics";
    e.cite_read = "Memory_Datasheets/47/NMC27C32.pdf p.3"; /* tACC 550 ns max */
    e.cite_verify = "Memory_Datasheets/47/NMC27C32.pdf p.7 Program Verify";
    using namespace tt27;
    e.truth = {"Memory_Datasheets/47/NMC27C32.pdf p.7 Table I",
               {
                   row("Read", L, L, X, X, X, X, Mode::READ),
                   row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                   row("Output Disable", X, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                   row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                   row("Program Verify", L, L, X, X, X, X, Mode::VERIFY),
                   row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
               }};
    e.pinout = PINOUT_NMC27C32(); /* 17-24 */
    return e;
}

inline const EpromSpec& nmc27c32() {
    static EpromSpec s = nmc27c32_kind("NMC27C32", 45000, 55000); /* p.5: tPW 45-55 ms */
    return s;
}

inline const EpromSpec& nmc27c32h() {
    static EpromSpec s = nmc27c32_kind("NMC27C32H", 9000, 11000); /* p.5: tPW 9-11 ms */
    return s;
}

/* W27C512.pdf (Winbond). */
inline const EpromSpec& w27c512() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "W27C512";
        e.size = 0x10000;
        e.kind = CE_LOW;
        e.vpp_on_oe = true;
        e.cite_modes = "W27C512.pdf p.3 Table of Operating Modes";
        e.cite_flow = "W27C512.pdf p.10-11 Smart Programming";
        e.cite_dc = "W27C512.pdf p.6-7 DC Programming";
        e.cite_ac = "W27C512.pdf p.7 AC Programming/Erase";
        e.cite_read = "W27C512.pdf p.6 Read AC";
        e.cite_vcc_seq = "W27C512.pdf p.7 note";
        e.cite_id = "W27C512.pdf p.3, p.8";
        e.cite_verify = "W27C512.pdf p.2 Program Verify";
        e.has_vid = true;                /* p.7: VID 11.5-12.5 V */
        e.tpw_min_us = 95;               /* p.7: TPWP 95-105 us */
        e.tpw_max_us = 105;
        e.t_as_us = 2;                   /* TAS */
        e.t_ds_us = 2;                   /* TDS */
        e.t_ah_us = 0;                   /* TAH */
        e.t_dh_us = 2;                   /* TDH */
        e.t_vps_us = 2;                  /* TOES */
        e.t_vph_us = 2;                  /* TOEH */
        e.t_vr_us = 2;                   /* TVR */
        e.t_vs_us = 2;                   /* TVS */
        e.t_acc_us = 1;                  /* p.6: TACC 120 ns max */
        e.max_pulses = 25;               /* p.10-11: X = 25 */
        e.final_check = true;            /* p.10-11: compare all bytes at VCC = 5 V */
        e.id_other_lines_low = true;     /* p.8: Others = VIL */
        e.manufacturer_id = 0xDA;        /* p.3 */
        e.device_id = 0x08;
        e.erase_vpe = true;              /* p.4: VPE 13.75-14.25 V on OE/VPP and A9 */
        e.tpwe_min_us = 95000;           /* p.7: TPWE 95-105 ms */
        e.tpwe_max_us = 105000;
        e.max_erase_pulses = 20;         /* p.12: Smart Erase, up to 20 pulses */
        e.t_ahc_us = 2;                  /* p.7: TAHC */
        e.cite_erase = "W27C512.pdf p.2 Erase Mode, p.12 Smart Erase";
        using namespace tt27;
        e.truth = {"W27C512.pdf p.3 Table of Operating Modes",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby (TTL)", H, X, X, X, X, X, Mode::STANDBY),
                       /* CE at VCC +- 0.3 V: a logic high */
                       row("Standby (CMOS)", H, X, X, X, X, X, Mode::STANDBY),
                       /* p.2: pulsing CE low starts the program */
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", L, L, X, X, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                       /* p.2: pulsing CE low starts the erase; data pins high */
                       row("Erase", L, HV, X, X, HV, L, Mode::ERASE, Pulse::CE),
                       /* VCC 3.75 V: VCC is always correct */
                       row("Erase Verify", L, L, X, X, X, X, Mode::VERIFY),
                       row("Erase Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                       row("Product Identifier-manufacturer", L, L, X, X, HV, L, Mode::ID),
                       row("Product Identifier-device", L, L, X, X, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_W27C512(); /* 25-28 */
        return e;
    }();
    return s;
}

/* ===================================================================
 * 24-pin parts from Memory_Datasheets/.
 * =================================================================== */

/* ------------------------------------------------------------------------
 * Memory_Datasheets/ folders 18, 20, 21, 23, 24 and 26. A page is a page of
 * the file of the part.
 * ------------------------------------------------------------------------ */

/* AMD Flashrite (AM27C64, AM27C128, AM27C256, AM27C020, AM27C080): the
 * datasheets give no programming AC or DC table and no flowchart. They refer
 * to the EPROM Products Data Book, which is not in the folder. The text gives
 * 100 us pulses, a verify after each pulse, VCC 6.25 V and VPP 12.75 V
 * +- 0.25 V, and the final verify at VCC = VPP = 5.25 V. The pulse width
 * range, the pulse limit and the setup and hold times are gaps: the model
 * has no rule for them (docs/METHOD.md). */
inline EpromSpec amd_flashrite(const char* part, uint32_t size, PulseKind kind, bool vpp_on_oe) {
    EpromSpec e{};
    e.part = part;
    e.size = size;
    e.kind = kind;
    e.vpp_on_oe = vpp_on_oe;
    e.vpp_read_any = true;           /* the read row: VPP X */
    e.has_vid = true;                /* "VH = 12.0 V +- 0.5 V" */
    e.tpw_min_us = 0;                /* "100 us" pulses, no range given */
    e.tpw_max_us = kNoMaxUs;
    e.t_acc_us = 1;
    e.max_pulses = kNoPulseLimit;    /* "until it verifies or the maximum pulses allowed is reached" */
    e.verify_with_vpp = true;        /* the verify row: VPP at the program level */
    e.final_check = true;            /* "verified at VCC = VPP = 5.25 V" */
    e.id_other_lines_low = true;
    e.manufacturer_id = 0x01;
    return e;
}

/* Memory_Datasheets/18/AM27C256.pdf (AMD, Rev J, July 1999). The 27256
 * kind: VPP on pin 1, the pulse is /CE low with /OE at VIH, the verify is
 * /CE at VIH and /OE at VIL. */
inline const EpromSpec& am27c256() {
    static EpromSpec s = [] {
        EpromSpec e = amd_flashrite("AM27C256", 0x8000, CE_LOW, false);
        e.cite_modes = "Memory_Datasheets/18/AM27C256.pdf p.6";
        e.cite_flow = "Memory_Datasheets/18/AM27C256.pdf p.5";
        e.cite_dc = "Memory_Datasheets/18/AM27C256.pdf p.5";
        e.cite_ac = "Memory_Datasheets/18/AM27C256.pdf p.5";
        e.cite_read = "Memory_Datasheets/18/AM27C256.pdf p.10";
        e.cite_vcc_seq = "Memory_Datasheets/18/AM27C256.pdf p.8 note 1";
        e.cite_id = "Memory_Datasheets/18/AM27C256.pdf p.5, p.6";
        e.cite_verify = "Memory_Datasheets/18/AM27C256.pdf p.5, p.6";
        e.verify_ce_high = true;         /* p.6: Program Verify CE# VIH, OE# VIL, VPP */
        e.device_id = 0x10;
        using namespace tt27;
        e.truth = {"Memory_Datasheets/18/AM27C256.pdf p.6 MODE SELECT TABLE",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", X, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby (TTL)", H, X, X, X, X, X, Mode::STANDBY),
                       /* CE# at VCC +- 0.3 V: a logic high */
                       row("Standby (CMOS)", H, X, X, X, X, X, Mode::STANDBY),
                       /* p.5: the program pulse on CE# */
                       row("Program", L, H, X, HV, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", H, L, X, HV, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, H, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                       /* note 3: the other address lines VIL */
                       row("Autoselect, Manufacturer Code", L, L, X, X, HV, L, Mode::ID),
                       row("Autoselect, Device Code", L, L, X, X, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_AM27C256(); /* 25-28 */
        return e;
    }();
    return s;
}

/* Memory_Datasheets/47/AM27C040.pdf (AMD, Rev E). The 27256 kind on 32
 * pins: CE#/PGM# on pin 22, A18 on pin 31. Conflict: the mode select table
 * (p.6) gives the Program Verify row with CE#/PGM# at VIL, and the Program
 * Verify text (p.5) gives CE#/PGM# at VIH. The model accepts both. */
inline const EpromSpec& am27c040() {
    static EpromSpec s = [] {
        EpromSpec e = amd_flashrite("AM27C040", 0x80000, CE_LOW, false);
        e.cite_modes = "Memory_Datasheets/47/AM27C040.pdf p.6";
        e.cite_flow = "Memory_Datasheets/47/AM27C040.pdf p.5";
        e.cite_dc = "Memory_Datasheets/47/AM27C040.pdf p.5";
        e.cite_ac = "Memory_Datasheets/47/AM27C040.pdf p.5";
        e.cite_read = "Memory_Datasheets/47/AM27C040.pdf p.10";
        e.cite_vcc_seq = "Memory_Datasheets/47/AM27C040.pdf p.8 note 1";
        e.cite_id = "Memory_Datasheets/47/AM27C040.pdf p.5, p.6";
        e.cite_verify = "Memory_Datasheets/47/AM27C040.pdf p.5, p.6";
        e.verify_ce_high = true;         /* p.5: the verify with CE#/PGM# at VIH */
        e.device_id = 0x9B;
        using namespace tt27;
        e.truth = {"Memory_Datasheets/47/AM27C040.pdf p.6 MODE SELECT TABLE",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby (TTL)", H, X, X, X, X, X, Mode::STANDBY),
                       /* CE#/PGM# at VCC +- 0.3 V: a logic high */
                       row("Standby (CMOS)", H, X, X, X, X, X, Mode::STANDBY),
                       /* p.5: the program pulse on CE#/PGM# */
                       row("Program", L, H, X, HV, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Verify", L, L, X, HV, X, X, Mode::VERIFY),
                       /* The table gives OE# X. With OE# at VIL the row is the p.5 verify. */
                       row("Program Inhibit", H, H, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                       /* note 3: the other address lines VIL */
                       row("Auto Select, Manufacturer Code", L, L, X, X, HV, L, Mode::ID),
                       row("Auto Select, Device Code", L, L, X, X, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_AM27C040();
        return e;
    }();
    return s;
}

/* Memory_Datasheets/23/M27C801.pdf (ST, September 2000). The M27C512 kind
 * with PRESTO IIB: MARGIN MODE, 50 us /E pulses with G/VPP at 12.75 V, at
 * most 25, CHECK ALL BYTES at VCC 6 V and 4.2 V. A19 on pin 1. */
inline const EpromSpec& m27c801() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "M27C801";
        e.size = 0x100000;
        e.kind = CE_LOW;
        e.vpp_on_oe = true;
        e.cite_modes = "Memory_Datasheets/23/M27C801.pdf p.3 Table 3";
        e.cite_flow = "Memory_Datasheets/23/M27C801.pdf p.9 Figure 8";
        e.cite_dc = "Memory_Datasheets/23/M27C801.pdf p.7 Table 9";
        e.cite_ac = "Memory_Datasheets/23/M27C801.pdf p.8 Table 11";
        e.cite_read = "Memory_Datasheets/23/M27C801.pdf p.8 Table 11";
        e.cite_vcc_seq = "Memory_Datasheets/23/M27C801.pdf p.7";
        e.cite_id = "Memory_Datasheets/23/M27C801.pdf p.10";
        e.cite_verify = "Memory_Datasheets/23/M27C801.pdf p.9";
        e.has_vid = true;                /* Table 9 */
        e.tpw_min_us = 45;               /* Table 11: tELEH 45-55 us (initial) */
        e.tpw_max_us = 55;
        e.t_as_us = 2;                   /* tAVEL */
        e.t_ds_us = 2;                   /* tQVEL */
        e.t_ah_us = 0;                   /* tEHAX */
        e.t_dh_us = 2;                   /* tEHQX */
        e.t_vps_us = 2;                  /* tVPHEL */
        e.t_vph_us = 2;                  /* tEHVPX */
        e.t_vr_us = 2;                   /* tVPLEL */
        e.t_vcs_us = 2;                  /* tVCHEL */
        e.t_acc_us = 1;                  /* tELQV 1 us max */
        e.max_pulses = 25;               /* Figure 8 */
        e.margin_mode = true;            /* Figure 8: SET / RESET MARGIN MODE */
        e.cite_margin = "Memory_Datasheets/23/M27C801.pdf p.7 Table 10, p.8 Figure 6";
        e.margin_select_bit = 8;         /* Figure 6: A8 high (5 V) */
        e.margin_set_bit = 10;           /* A10 high SET, low RESET */
        e.t_a9h_vph_us = 2;              /* Table 10 */
        e.t_vph_el_us = 2;
        e.t_a10_eh_us = 1;
        e.t_exa10x_us = 1;
        e.t_exvpx_us = 2;
        e.t_vpxa9x_us = 2;
        e.final_check = true;            /* Figure 8: CHECK ALL BYTES at 6 V and 4.2 V */
        e.id_other_lines_low = true;     /* p.10 */
        e.manufacturer_id = 0x20;        /* p.3 Table 4 */
        e.device_id = 0x42;
        using namespace tt27;
        e.truth = {"Memory_Datasheets/23/M27C801.pdf p.3 Table 3, Table 4",
                   {
                       row("Read", L, L, X, X, X, X, Mode::READ),
                       row("Output Disable", L, H, X, X, X, X, Mode::OUTPUT_DISABLE),
                       row("Program", L, HV, X, X, X, X, Mode::PROGRAM, Pulse::CE),
                       row("Program Inhibit", H, HV, X, X, X, X, Mode::PROGRAM_INHIBIT),
                       row("Standby", H, X, X, X, X, X, Mode::STANDBY),
                       /* Table 4: A0 VIL */
                       row("Electronic Signature, Manufacturer's Code", L, L, X, X, HV, L, Mode::ID),
                       /* Table 4: A0 VIH */
                       row("Electronic Signature, Device Code", L, L, X, X, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_M27C801(); /* 25-32 */
        return e;
    }();
    return s;
}

/* Memory_Datasheets/47/W27C020.pdf (Winbond, Preliminary, Revision A1,
 * September 1998). An electrically erasable EPROM: /PGM on pin 31, VPP on
 * pin 1. Program at VPP 12 V with a 100 us pulse on /PGM, at most 25 (p.10).
 * Erase (p.2, p.11): VPP and A9 at 14 V, A0 and the other address pins low,
 * the data pins high, a 100 ms chip erase pulse on /PGM, at most 20. */
inline const EpromSpec& w27c020() {
    static EpromSpec s = [] {
        EpromSpec e{};
        e.part = "W27C020";
        e.size = 0x40000;
        e.kind = PGM_LOW;
        e.cite_modes = "Memory_Datasheets/47/W27C020.pdf p.3 Table of Operating Modes";
        e.cite_flow = "Memory_Datasheets/47/W27C020.pdf p.10 Smart Programming";
        e.cite_dc = "Memory_Datasheets/47/W27C020.pdf p.7 DC Programming";
        e.cite_ac = "Memory_Datasheets/47/W27C020.pdf p.7 AC Programming/Erase";
        e.cite_read = "Memory_Datasheets/47/W27C020.pdf p.6 Read AC";
        e.cite_vcc_seq = "Memory_Datasheets/47/W27C020.pdf p.7 note";
        e.cite_id = "Memory_Datasheets/47/W27C020.pdf p.3";
        e.cite_verify = "Memory_Datasheets/47/W27C020.pdf p.2 Program Verify Mode";
        e.cite_erase = "Memory_Datasheets/47/W27C020.pdf p.2 Erase Mode, p.11 Smart Erase";
        e.has_vid = true;                /* p.7: VID 11.5-12.5 V */
        e.tpw_min_us = 95;               /* p.7: TPWP 95-105 us */
        e.tpw_max_us = 105;
        e.t_as_us = 2;                   /* TAS */
        e.t_ds_us = 2;                   /* TDS */
        e.t_ah_us = 0;                   /* TAH */
        e.t_dh_us = 2;                   /* TDH */
        e.t_oes_us = 2;                  /* TOES */
        e.t_vps_us = 2;                  /* TVPS */
        e.t_ces_us = 2;                  /* TCES */
        e.t_acc_us = 1;                  /* p.6: TACC 120 ns max */
        e.max_pulses = 25;               /* p.10: X = 25 */
        e.verify_with_vpp = true;        /* p.3: Program Verify with VPP at VPP */
        e.final_check = true;            /* p.10: compare all bytes at VCC = VPP = 5 V */
        e.id_vpp_at_vcc = true;          /* p.3: VPP = VCC in the identifier rows */
        e.manufacturer_id = 0xDA;        /* p.3 */
        e.device_id = 0x85;
        e.erase_vpe = true;              /* p.4: VPE 13.75-14.25 V on VPP and A9 */
        e.tpwe_min_us = 95000;           /* p.7: TPWE 95-105 ms */
        e.tpwe_max_us = 105000;
        e.max_erase_pulses = 20;         /* p.11: X = 20 */
        e.erase_verify_with_vpp = true;  /* p.2 Erase Verify Mode: VPP = VPE */
        e.t_ahc_us = 2;                  /* p.7: TAHE */
        using namespace tt27;
        e.truth = {"Memory_Datasheets/47/W27C020.pdf p.3 Table of Operating Modes",
                   {
                       row("Read", L, L, X, H, X, X, Mode::READ),
                       row("Output Disable", L, H, X, H, X, X, Mode::OUTPUT_DISABLE),
                       row("Standby (TTL)", H, X, X, H, X, X, Mode::STANDBY),
                       /* CE at VCC +- 0.3 V: a logic high */
                       row("Standby (CMOS)", H, X, X, H, X, X, Mode::STANDBY),
                       row("Program", L, H, L, HV, X, X, Mode::PROGRAM, Pulse::WE),
                       row("Program Verify", L, L, H, HV, X, X, Mode::VERIFY),
                       row("Program Inhibit", H, X, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                       /* p.2: A0 VIL; the data pins high */
                       row("Erase", L, H, L, HV, HV, L, Mode::ERASE, Pulse::WE),
                       row("Erase Verify", L, L, H, HV, X, X, Mode::VERIFY),
                       row("Erase Inhibit", H, X, X, HV, X, X, Mode::PROGRAM_INHIBIT),
                       row("Product Identifier-manufacturer", L, L, X, H, HV, L, Mode::ID),
                       row("Product Identifier-device", L, L, X, H, HV, H, Mode::ID),
                   }};
        e.pinout = PINOUT_W27C020(); /* 25-32 */
        return e;
    }();
    return s;
}

/* ---- The baseline parts of the family ------------------------------------ */

struct EpromPart {
    const char* name;
    const EpromSpec& (*spec)();
    uint32_t start;     /* the first address of the write */
    uint32_t len;       /* the length of the write */
    uint32_t slow_byte; /* this byte of the write needs `pulses` pulses */
    uint32_t pulses;    /* 0: each byte needs one pulse */
    uint16_t chip_id;   /* 0: the part has no chip ID */
    const char* one_erase; /* the cite of an erase with exactly one pulse (nullptr: not erasable) */
};

static const EpromPart kEpromParts[] = {
    {"I2764A", i2764a, 0x0100, 8, 2, 2, 0x8908, nullptr},
    {"AM27C256", am27c256, 0x7F00, 16, 3, 3, 0x0110, nullptr},
    {"M27C512", m27c512, 0x1000, 64, 0, 0, 0x203D, nullptr},
    {"W27C512", w27c512, 0x0000, 16, 3, 3, 0xDA08,
     "W27C512.pdf p.2: one erase pulse"},
    {"M27C1001", m27c1001, 0x1FF00, 32, 0, 0, 0x2005, nullptr},
    {"W27C020", w27c020, 0x3FF00, 16, 3, 3, 0xDA85,
     "Memory_Datasheets/47/W27C020.pdf p.2, p.11: one erase pulse"},
    {"AM27C040", am27c040, 0x7FF00, 16, 3, 3, 0x019B, nullptr},
    {"M27C801", m27c801, 0xFFF00, 16, 3, 3, 0x2042, nullptr},
    {"2716", i2716, 0x100, 4, 0, 0, 0, nullptr},
    {"2732A", i2732a, 0x200, 4, 0, 0, 0, nullptr},
    {"M2732", m2732, 0x200, 4, 0, 0, 0, nullptr},
    {"M2732A", m2732a_intel, 0x200, 4, 0, 0, 0, nullptr},
    {"MBM2732", mbm2732, 0x200, 4, 0, 0, 0, nullptr},
    {"MBM2732A", mbm2732a, 0x200, 4, 0, 0, 0, nullptr},
    {"NMC2732", nmc2732, 0x200, 4, 0, 0, 0, nullptr},
    {"NMC27C32", nmc27c32, 0x200, 4, 0, 0, 0, nullptr},
    {"NMC27C32H", nmc27c32h, 0x200, 4, 0, 0, 0, nullptr},
};

}  // namespace ds
