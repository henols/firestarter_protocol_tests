/*
 * The baseline 28C EEPROM parts, for the
 * model of eeprom28c.h. Each value cites its datasheet page. A page is the page of
 * the PDF. The PDFs are in datasheets/ of henols/firestarter_app. A path that
 * starts with Memory_Datasheets/ is a path below that directory.
 */

#pragma once

#include "eeprom28c.h"

namespace ds {

/* ------------------------------------------------------- truth tables */

/* A row of the mode tables below. The parts have no VPP pin, no second
 * select pin and no D/NV pin, and only the ID rows give A9 or A0: those
 * columns are X. */
inline TruthRow row28(const char* name, T ce, T oe, T we, T a9, Mode mode, Pulse pulse = Pulse::NONE) {
    return TruthRow{name, ce, oe, we, T::X, T::X, a9, T::X, T::X, mode, pulse};
}

/* The Atmel "Operating Modes" table (CE, OE, WE, I/O). The AT28C256 (p.11
 * Table 6-1), AT28C64B (p.5), AT28C16, AT28C17 and AT28C64 (p.4) print
 * these seven rows. The AT28C010 and AT28C040 (p.4) print the first six
 * (no Chip Erase row). The Write Inhibit rows print the I/O as a dash (not
 * given). Where an X of a row covers the Read or the Write row, the checker
 * uses that row (truth_table.h). */
inline TruthTable atmel_modes(const char* cite, bool chip_erase) {
    TruthTable t{cite,
                 {
                     row28("Read", T::L, T::L, T::H, T::X, Mode::READ),
                     row28("Write", T::L, T::H, T::L, T::X, Mode::WRITE),
                     row28("Standby/Write Inhibit", T::H, T::X, T::X, T::X, Mode::STANDBY),
                     row28("Write Inhibit", T::X, T::X, T::H, T::X, Mode::WRITE_INHIBIT),
                     row28("Write Inhibit", T::X, T::L, T::X, T::X, Mode::WRITE_INHIBIT),
                     row28("Output Disable", T::X, T::H, T::X, T::X, Mode::OUTPUT_DISABLE),
                 }};
    if (chip_erase) {
        /* VH = 12.0 V +- 0.5 V */
        t.rows.push_back(row28("Chip Erase", T::L, T::HV, T::L, T::X, Mode::ERASE));
    }
    return t;
}

/* The Xicor "Mode Selection" table (CE, OE, WE, Mode, I/O): X2864A.pdf p.2,
 * X2816A.pdf p.2 and X28C256.pdf p.11 print these five rows. The Write
 * Inhibit rows print the I/O as a dash (not given). */
inline TruthTable xicor_modes(const char* cite) {
    return TruthTable{cite,
                      {
                          row28("Read", T::L, T::L, T::H, T::X, Mode::READ),
                          row28("Write", T::L, T::H, T::L, T::X, Mode::WRITE),
                          row28("Standby and Write Inhibit", T::H, T::X, T::X, T::X, Mode::STANDBY),
                          row28("Write Inhibit", T::X, T::L, T::X, T::X, Mode::WRITE_INHIBIT),
                          row28("Write Inhibit", T::X, T::X, T::H, T::X, Mode::WRITE_INHIBIT),
                      }};
}

/* The Catalyst "Mode Selection" table (CE, WE, OE, I/O, Power):
 * CAT28C64B.pdf p.3 and CAT28C256.pdf p.4 print these five rows. The table
 * draws the write pulses as a low pulse. */
inline TruthTable catalyst_modes(const char* cite) {
    return TruthTable{cite,
                      {
                          row28("Read", T::L, T::L, T::H, T::X, Mode::READ),
                          row28("Byte Write (WE Controlled)", T::L, T::H, T::L, T::X, Mode::WRITE, Pulse::WE),
                          row28("Byte Write (CE Controlled)", T::L, T::H, T::L, T::X, Mode::WRITE, Pulse::CE),
                          row28("Standby, and Write Inhibit", T::H, T::X, T::X, T::X, Mode::STANDBY),
                          /* High-Z, power ACTIVE */
                          row28("Read and Write Inhibit", T::X, T::H, T::H, T::X, Mode::OUTPUT_DISABLE),
                      }};
}

/* ------------------------------------------------------- DIP pinouts */

/* AT28C256.pdf: Microchip DS20006386B (2020-2022). */
inline const Eeprom28Spec& at28c256() {
    static Eeprom28Spec s = [] {
        Eeprom28Spec e{};
        e.part = "AT28C256";
        e.cite = "AT28C256.pdf p.10 Device Operation";
        e.cite_poll = "AT28C256.pdf p.10, p.19-20";
        e.cite_sdp = "AT28C256.pdf p.16-17";
        e.size = 0x8000;
        e.page_size = 64;              /* p.6, p.10: A6-A14 */
        e.t_wc_us = 10000;             /* p.14 Table 6-4 */
        e.t_blc_us = 150;              /* p.10, p.14 Table 6-4 */
        e.has_toggle_bit = true;       /* p.10 */
        e.has_sdp = true;              /* p.10 */
        e.has_software_erase = true;   /* p.11 "Optional Chip Erase Mode" */
        e.t_ec_us = 20000;             /* AT28C_Software_Chip_Erase.pdf p.1 */
        e.cite_erase = "AT28C_Software_Chip_Erase.pdf p.1 note 2";
        e.id_base = 0x7FC0;            /* p.11 Device Identification */
        e.cite_id = "AT28C256.pdf p.11 Device Identification";
        e.hv_erase_ts_us = 5;          /* p.15 6.10 note 1 */
        e.hv_erase_th_us = 5;
        e.hv_erase_tw_us = 10000;      /* p.15 6.10 note 2 */
        e.cite_hv_erase = "AT28C256.pdf p.15 6.10";
        e.t_puw_us = 5000;
        e.cite_pu = "AT28C256.pdf p.10 VCC power-on delay, 5 ms (typical)";
        e.truth = atmel_modes("AT28C256.pdf p.11 Table 6-1 Operating Modes", true);
        e.pinout = PINOUT_AT28C256();
        return e;
    }();
    return s;
}

/* AT28C64B.pdf: Atmel 0270L-PEEPR-2/09. */
inline const Eeprom28Spec& at28c64b() {
    static Eeprom28Spec s = [] {
        Eeprom28Spec e{};
        e.part = "AT28C64B";
        e.cite = "AT28C64B.pdf p.3 4.3 Page Write";
        e.cite_poll = "AT28C64B.pdf p.4 4.4-4.5";
        e.cite_sdp = "AT28C64B.pdf p.10";
        e.size = 0x2000;
        e.page_size = 64;              /* p.3: A6-A12 */
        e.t_wc_us = 10000;             /* p.9 16 */
        e.t_blc_us = 150;
        e.has_toggle_bit = true;       /* p.4 4.5 */
        e.has_sdp = true;              /* p.4 4.6.2, p.10: 1555H/0AAAH */
        e.id_base = 0x1FC0;            /* p.4 4.7 */
        e.cite_id = "AT28C64B.pdf p.4 4.7";
        e.hv_erase_ts_us = 1;          /* p.9 18 */
        e.hv_erase_th_us = 1;
        e.hv_erase_tw_us = 10000;
        e.cite_hv_erase = "AT28C64B.pdf p.9 18";
        e.t_puw_us = 5000;
        e.cite_pu = "AT28C64B.pdf p.4 VCC power-on delay, 5 ms (typical)";
        e.truth = atmel_modes("AT28C64B.pdf p.5 6. Operating Modes", true);
        e.pinout = PINOUT_AT28C64B();
        return e;
    }();
    return s;
}

/* X2864A.pdf: Xicor, May 1985. */
inline const Eeprom28Spec& x2864a() {
    static Eeprom28Spec s = [] {
        Eeprom28Spec e{};
        e.part = "X2864A";
        e.cite = "X2864A.pdf p.6-7 Page Write Operation";
        e.cite_poll = "X2864A.pdf p.7 DATA Polling";
        e.size = 0x2000;
        e.page_size = 16;              /* p.7: A4-A12 */
        e.t_wc_us = 10000;             /* p.4, p.6 */
        e.t_blc_us = 20;               /* p.6 */
        e.t_blc_min_us = 3;            /* p.6 */
        e.blc_from_fall = true;        /* p.7: "within 20 us of the falling edge of WE of the preceding cycle" */
        e.t_plw_us = 150;              /* p.6 tPLW */
        e.t_dv_ns = 300;               /* p.4 tDV */
        e.cite_wp = "X2864A.pdf p.4";
        e.truth = xicor_modes("X2864A.pdf p.2 (3-42) Mode Selection");
        e.pinout = PINOUT_X2864A();
        return e;
    }();
    return s;
}

/* The AT28C010 and AT28C040 (Atmel, Memory_Datasheets/31): a page load with
 * SDP, DATA polling and the toggle bit, 128 identification bytes. */
inline Eeprom28Spec at28c0x0(const char* part, const char* cite, const char* sdp,
                             const char* poll, const char* id, uint32_t size, uint32_t page) {
    Eeprom28Spec e{};
    e.part = part;
    e.cite = cite;
    e.cite_poll = poll;
    e.cite_sdp = sdp;
    e.size = size;
    e.page_size = page;
    e.t_wc_us = 10000;             /* p.7 tWC */
    e.t_blc_us = 150;              /* p.3, p.7 tBLC */
    e.has_toggle_bit = true;       /* p.3 */
    e.has_sdp = true;              /* p.3, p.8 */
    /* The software chip erase: the datasheet (AT28C010 p.4, AT28C040 p.3)
     * names a 6-byte code and refers to the application note. */
    e.has_software_erase = true;
    e.t_ec_us = 20000;             /* AT28C_Software_Chip_Erase.pdf p.1 */
    e.cite_erase = "AT28C_Software_Chip_Erase.pdf p.1 note 2";
    e.id_base = size - 128;        /* the top 128 bytes */
    e.id_bytes = 128;
    e.cite_id = id;
    return e;
}

/* Memory_Datasheets/31/AT28C010.pdf: Atmel 0353C. */
inline const Eeprom28Spec& at28c010() {
    static Eeprom28Spec s = [] {
        Eeprom28Spec e = at28c0x0("AT28C010", "Memory_Datasheets/31/AT28C010.pdf p.3 Page Write",
                                  "Memory_Datasheets/31/AT28C010.pdf p.3, p.8",
                                  "Memory_Datasheets/31/AT28C010.pdf p.3, p.9",
                                  "Memory_Datasheets/31/AT28C010.pdf p.4 Device Identification", 0x20000, 128);
        e.hv_erase_ts_us = 5;          /* p.7 Chip Erase Waveforms */
        e.hv_erase_th_us = 10000;      /* p.7: tW = tH = 10 ms */
        e.hv_erase_tw_us = 10000;
        e.cite_hv_erase = "Memory_Datasheets/31/AT28C010.pdf p.7";
        e.t_puw_us = 5000;
        e.cite_pu = "Memory_Datasheets/31/AT28C010.pdf p.3 VCC power-on delay, 5 ms (typical)";
        e.truth = atmel_modes("Memory_Datasheets/31/AT28C010.pdf p.4 Operating Modes", false);
        e.pinout = PINOUT_AT28C010();
        return e;
    }();
    return s;
}

/* A byte-write part with the chip clear (/OE at VH, tS = tH = 1 us, tW 10 ms)
 * and 32 identification bytes at the top. */
inline Eeprom28Spec byte28(const char* part, const char* cite, const char* poll, uint32_t size, uint64_t t_wc_us,
                           const char* id, const char* hv_erase) {
    Eeprom28Spec e{};
    e.part = part;
    e.cite = cite;
    e.cite_poll = poll;
    e.size = size;
    e.page_size = 1;
    e.byte_write = true;
    e.t_wc_us = t_wc_us;
    e.id_base = size - 32;
    e.id_bytes = 32;
    e.cite_id = id;
    e.hv_erase_ts_us = 1;
    e.hv_erase_th_us = 1;
    e.hv_erase_tw_us = 10000;
    e.cite_hv_erase = hv_erase;
    return e;
}

/* Memory_Datasheets/32/AT28C16.pdf: Atmel 0540B-10/98. tWC from the fall of
 * /WE or /CE (p.6 waveforms). */
inline const Eeprom28Spec& at28c16() {
    static Eeprom28Spec s = [] {
        Eeprom28Spec e = byte28("AT28C16", "Memory_Datasheets/32/AT28C16.pdf p.3 Byte Write",
                                "Memory_Datasheets/32/AT28C16.pdf p.3", 0x800, 1000,
                                "Memory_Datasheets/32/AT28C16.pdf p.3 Device Identification",
                                "Memory_Datasheets/32/AT28C16.pdf p.3, p.7");
        e.wc_from_fall = true;
        e.t_wp_max_ns = 1000;          /* p.6 tWP 100-1000 ns */
        e.cite_wp = "Memory_Datasheets/32/AT28C16.pdf p.6";
        e.t_puw_us = 5000;
        e.cite_pu = "Memory_Datasheets/32/AT28C16.pdf p.3 VCC power on delay, 5 ms (typical)";
        e.truth = atmel_modes("Memory_Datasheets/32/AT28C16.pdf p.4 Operating Modes", true);
        e.pinout = PINOUT_AT28C16();
        return e;
    }();
    return s;
}

/* ---- The baseline parts of the family ------------------------------------ */

struct Eeprom28Part {
    const char* name;
    const Eeprom28Spec& (*spec)();
    const char* erase_cite;
};

static const char* const kSoftwareEraseNote = "AT28C_Software_Chip_Erase.pdf p.1: every byte FFH";

static const Eeprom28Part kEeprom28Parts[] = {
    {"AT28C16", at28c16, "AT28C16.pdf p.2: no software chip erase"},
    {"AT28C64B", at28c64b, kSoftwareEraseNote},
    {"X2864A", x2864a, "X2864A.pdf p.7: no software chip erase"},
    {"AT28C256", at28c256, kSoftwareEraseNote},
    {"AT28C010", at28c010, kSoftwareEraseNote},
};

}  // namespace ds
