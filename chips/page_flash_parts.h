/*
 * The baseline 5 V page flash parts, for the
 * model of page_flash.h. Each value cites its datasheet page. A page is the page of
 * the PDF. The PDFs are in datasheets/ of henols/firestarter_app. A path that
 * starts with Memory_Datasheets/ is a path below that directory.
 */

#pragma once

#include "page_flash.h"

namespace ds {

/* The Atmel application note "Software Chip Erase (for AT29 Series Flash
 * Family)", Rev. 0550B-10/98. The AT29 datasheets give no erase code and
 * point to it. */
#define NOTE_0550B "Memory_Datasheets/04/Atmel_AT29_Software_Chip_Erase_0550B.pdf"

/* The Operating Modes table of an Atmel AT29 datasheet. All AT29 files print
 * the same rows in the same order:
 *   Read                     VIL VIL VIH  Ai                         DOUT
 *   Program                  VIL VIH VIL  Ai                         DIN
 *   5V Chip Erase            VIL VIH VIL  Ai              (some parts)
 *   Standby/Write Inhibit    VIH  X   X   X                          High Z
 *   Program Inhibit           X   X  VIH                 (AT29C256: Write Inhibit)
 *   Program Inhibit           X  VIL  X                  (AT29C256: Write Inhibit)
 *   Output Disable            X  VIH  X                              High Z
 *   High Voltage Chip Erase  VIL  VH VIL  X                          High Z (AT29C256)
 *   Product Identification
 *     Hardware               VIL VIL VIH  A1-An = VIL, A9 = VH, A0   Manufacturer, Device Code
 *     Software                            A0 = VIL, A0 = VIH         Manufacturer, Device Code
 * The I/O cell of the two Program Inhibit rows is empty: WRITE_INHIBIT.
 * The check (truth_table.h) cannot run the two Software rows, so they are
 * not in the table: they give no pin levels, and the part is in the product
 * ID mode only after the entry code (p.10 or p.12 flow).
 * "5V Chip Erase" has the pin levels of one write cycle: the row is one bus
 * cycle of the six-byte erase code (note 0550B p.1). `inhibit` is the name
 * of the two inhibit rows in the file. */
inline TruthTable at29_truth(const char* cite, bool chip_erase_5v, bool hv_chip_erase,
                             const char* inhibit = "Program Inhibit") {
    TruthTable t{cite, {}};
    t.rows.push_back({"Read", T::L, T::L, T::H, T::X, T::X, T::X, T::X, T::X, Mode::READ, Pulse::NONE});
    t.rows.push_back({"Program", T::L, T::H, T::L, T::X, T::X, T::X, T::X, T::X, Mode::WRITE, Pulse::NONE});
    if (chip_erase_5v) {
        t.rows.push_back({"5V Chip Erase", T::L, T::H, T::L, T::X, T::X, T::X, T::X, T::X, Mode::WRITE, Pulse::NONE});
    }
    t.rows.push_back(
        {"Standby/Write Inhibit", T::H, T::X, T::X, T::X, T::X, T::X, T::X, T::X, Mode::STANDBY, Pulse::NONE});
    t.rows.push_back(
        {inhibit, T::X, T::X, T::H, T::X, T::X, T::X, T::X, T::X, Mode::WRITE_INHIBIT, Pulse::NONE});
    t.rows.push_back(
        {inhibit, T::X, T::L, T::X, T::X, T::X, T::X, T::X, T::X, Mode::WRITE_INHIBIT, Pulse::NONE});
    t.rows.push_back(
        {"Output Disable", T::X, T::H, T::X, T::X, T::X, T::X, T::X, T::X, Mode::OUTPUT_DISABLE, Pulse::NONE});
    if (hv_chip_erase) {
        /* VH = 12.0 V +-0.5 V (note 3). */
        t.rows.push_back(
            {"High Voltage Chip Erase", T::L, T::HV, T::L, T::X, T::X, T::X, T::X, T::X, Mode::ERASE, Pulse::NONE});
    }
    /* A1-An = VIL: the adapter address is 0. A9 = VH. */
    t.rows.push_back({"Product Identification Hardware (A0 = VIL)", T::L, T::L, T::H, T::X, T::X, T::HV, T::L, T::X,
                      Mode::ID, Pulse::NONE});
    t.rows.push_back({"Product Identification Hardware (A0 = VIH)", T::L, T::L, T::H, T::X, T::X, T::HV, T::H, T::X,
                      Mode::ID, Pulse::NONE});
    return t;
}

/* The TABLE OF OPERATING MODES (Operating Mode Selection) of a Winbond
 * W29C or W29EE datasheet. All the files print the same rows in the same
 * order:
 *   Read                         VIL VIL VIH  AIN                       Dout
 *   Write                        VIL VIH VIL  AIN                       Din
 *   Standby                      VIH  X   X   X                         High Z
 *   Write Inhibit                 X  VIL  X   X                         High Z/DOUT
 *                                 X   X  VIH  X                         High Z/DOUT
 *   Output Disable                X  VIH  X   X                         High Z
 *   5-Volt Software Chip Erase   VIL VIH VIL  AIN                       DIN (not W29C040)
 *   Product ID                   VIL VIL VIH  A0 = VIL; A1-An = VIL; A9 = VHH   Manufacturer Code
 *                                VIL VIL VIH  A0 = VIH; A1-An = VIL; A9 = VHH   Device Code
 * DQ of the two Write Inhibit rows is "High Z/DOUT": WRITE_INHIBIT.
 * "5-Volt Software Chip Erase" has the pin levels of one write cycle: the
 * row is one bus cycle of the six-byte erase code (p.7). */
inline TruthTable winbond_truth(const char* cite, bool chip_erase_5v) {
    TruthTable t{cite, {}};
    t.rows.push_back({"Read", T::L, T::L, T::H, T::X, T::X, T::X, T::X, T::X, Mode::READ, Pulse::NONE});
    t.rows.push_back({"Write", T::L, T::H, T::L, T::X, T::X, T::X, T::X, T::X, Mode::WRITE, Pulse::NONE});
    t.rows.push_back({"Standby", T::H, T::X, T::X, T::X, T::X, T::X, T::X, T::X, Mode::STANDBY, Pulse::NONE});
    t.rows.push_back(
        {"Write Inhibit", T::X, T::L, T::X, T::X, T::X, T::X, T::X, T::X, Mode::WRITE_INHIBIT, Pulse::NONE});
    t.rows.push_back(
        {"Write Inhibit", T::X, T::X, T::H, T::X, T::X, T::X, T::X, T::X, Mode::WRITE_INHIBIT, Pulse::NONE});
    t.rows.push_back(
        {"Output Disable", T::X, T::H, T::X, T::X, T::X, T::X, T::X, T::X, Mode::OUTPUT_DISABLE, Pulse::NONE});
    if (chip_erase_5v) {
        t.rows.push_back({"5-Volt Software Chip Erase", T::L, T::H, T::L, T::X, T::X, T::X, T::X, T::X, Mode::WRITE,
                          Pulse::NONE});
    }
    /* A1-An = VIL: the adapter address is 0. VHH = 12 V. */
    t.rows.push_back(
        {"Product ID (A0 = VIL)", T::L, T::L, T::H, T::X, T::X, T::HV, T::L, T::X, Mode::ID, Pulse::NONE});
    t.rows.push_back(
        {"Product ID (A0 = VIH)", T::L, T::L, T::H, T::X, T::X, T::HV, T::H, T::X, Mode::ID, Pulse::NONE});
    return t;
}

/* AT29C010A.pdf: Atmel 0394F-FLASH-02/03. */
inline const PageFlashSpec& at29c010a() {
    static PageFlashSpec s = [] {
        PageFlashSpec e{};
        e.part = "AT29C010A";
        e.cite_page = "AT29C010A.pdf p.2 Program, p.9";
        e.cite_sdp = "AT29C010A.pdf p.10 note 4";
        e.cite_id = "AT29C010A.pdf p.12";
        e.cite_erase = "AT29C010A.pdf p.4, " NOTE_0550B " p.1";
        e.cite_lockout = "AT29C010A.pdf p.12 Boot Block Lockout";
        e.cite_hw_id = "AT29C010A.pdf p.5 Operating Modes";
        e.size = 0x20000;
        e.page_size = 128;             /* p.2: A7-A16 */
        e.t_wc_us = 10000;             /* p.9 */
        e.t_blc_us = 150;              /* p.2, p.9: from the previous rise */
        e.t_load_end_us = 150;
        e.full_sector_required = true; /* p.2, p.9 note 3, p.10 note 4 */
        e.t_protected_us = 10000;      /* p.3: the timers run, polling for t_WC */
        e.disable_takes_data = true;   /* p.10: LOAD DATA TO PAGE after the code */
        e.t_ida_us = 10000;            /* p.12: PAUSE 10 mS */
        e.id_mask = 0xFFFE;            /* p.12 note 2: A1-A15 = VIL */
        e.manufacturer_id = 0x1F;      /* p.5 note 4, p.12 note 5 */
        e.device_id = 0xD5;
        e.has_boot_blocks = true;      /* p.4 */
        e.t_lockout_us = 20000;        /* p.12: PAUSE 20 mS */
        e.has_vh = true;               /* p.5 note 3: 12.0 V +-0.5 V */
        e.t_erase_us = 20000;          /* note p.1: tEC 20 ms max */
        e.boot_block_size = 0x2000;    /* p.4: 8K bytes */
        e.t_puw_us = 5000;
        e.cite_pu = "AT29C010A.pdf p.3 VCC power on delay, 5 ms (typical)";
        e.truth = at29_truth("AT29C010A.pdf p.5 Operating Modes", true, false);
        e.pinout = PINOUT_AT29C010A();
        return e;
    }();
    return s;
}

/* W29C020C.pdf: Winbond Revision A4, 2002-02-18. */
inline const PageFlashSpec& w29c020c() {
    static PageFlashSpec s = [] {
        PageFlashSpec e{};
        e.part = "W29C020C";
        e.cite_page = "W29C020C.pdf p.3 Page Write Mode";
        e.cite_sdp = "W29C020C.pdf p.6";
        e.cite_id = "W29C020C.pdf p.8";
        e.cite_erase = "W29C020C.pdf p.7";
        e.cite_lockout = "W29C020C.pdf p.9";
        e.cite_hw_id = "W29C020C.pdf p.5";
        e.size = 0x40000;
        e.page_size = 128;             /* p.3: A7-A17 */
        e.t_wc_us = 10000;             /* p.12 */
        e.t_blc_us = 200;              /* p.3, p.12 */
        e.t_load_end_us = 200;
        e.shipped_with_sdp = true;     /* p.3 */
        e.t_protected_us = 0;          /* p.3: "the write operation will not be activated" */
        e.t_ida_us = 10;               /* p.8: Pause 10 uS */
        e.alt_id_entry = true;         /* p.8 note (7) */
        e.id_mask = 0x1FFFE;           /* p.8 note (2): A1-A16 = VIL */
        e.manufacturer_id = 0xDA;      /* p.5, p.8 */
        e.device_id = 0x45;
        e.t_erase_us = 50000;          /* p.7: Pause 50 mS */
        e.has_boot_blocks = true;      /* p.4 */
        /* p.9: the table gives "Pause 10 uS", the flow "Pause 10 mS". The
         * model takes the longer pause. */
        e.t_lockout_us = 10000;
        /* p.5: VHH = 12 V, with no tolerance. The model takes +-0.5 V, and
         * the top is the absolute maximum of p.10. */
        e.has_vh = true;
        e.boot_block_size = 0x2000;    /* p.4: 8K bytes */
        e.t_pur_us = 100;
        e.t_puw_us = 5000;
        e.cite_pu = "W29C020C.pdf p.11 TPU.READ, TPU.WRITE";
        e.truth = winbond_truth("W29C020C.pdf p.5 Table of Operating Modes", true);
        /* VDD (the power supply, p.2 Pin Description) is VCC. */
        e.pinout = PINOUT_W29C020C();
        return e;
    }();
    return s;
}

/* Memory_Datasheets/08/AT29C256.pdf: Atmel 0046L. */
inline const PageFlashSpec& at29c256() {
    static PageFlashSpec s = [] {
        PageFlashSpec e{};
        e.part = "AT29C256";
        e.cite_page = "Memory_Datasheets/08/AT29C256.pdf p.2, p.7";
        e.cite_sdp = "Memory_Datasheets/08/AT29C256.pdf p.8";
        e.cite_id = "Memory_Datasheets/08/AT29C256.pdf p.10";
        e.cite_erase = "Memory_Datasheets/08/AT29C256.pdf p.1, p.3, " NOTE_0550B " p.1";
        e.cite_hw_id = "Memory_Datasheets/08/AT29C256.pdf p.4";
        e.cite_hv_erase = "Memory_Datasheets/08/AT29C256.pdf p.4 Operating Modes";
        e.size = 0x8000;
        e.page_size = 64;              /* p.2: A6-A14 */
        e.t_wc_us = 10000;             /* p.7 */
        e.t_blc_us = 150;              /* p.2, p.7: from the previous rise */
        e.t_load_end_us = 150;         /* p.2 */
        e.full_sector_required = true; /* p.2, p.7 note 3: indeterminate */
        e.t_protected_us = 10000;      /* p.3: the timers run for t_WC */
        e.disable_takes_data = true;   /* p.8 note 4: 64 bytes after each code */
        e.t_ida_us = 10000;            /* p.10: PAUSE 10 mS */
        e.id_mask = 0x7FFE;            /* p.10 note 2: A1-A14 = VIL */
        e.manufacturer_id = 0x1F;      /* p.4 note 4, p.10 note 5 */
        e.device_id = 0xDC;
        e.t_erase_us = 10000;          /* p.1: 10 ms; the note gives 20 ms max */
        e.has_vh = true;               /* p.4 note 3: 12.0 V +-0.5 V */
        e.hv_erase = true;             /* p.4: CE L, OE VH, WE L */
        e.t_puw_us = 5000;
        e.cite_pu = "Memory_Datasheets/08/AT29C256.pdf p.3 VCC power on delay, 5 ms (typical)";
        e.truth = at29_truth("Memory_Datasheets/08/AT29C256.pdf p.4 Operating Modes", true, true, "Write Inhibit");
        e.pinout = PINOUT_AT29C256();
        return e;
    }();
    return s;
}

/* Memory_Datasheets/09/AT29C040A.pdf: Atmel 0333H-04/02. */
inline const PageFlashSpec& at29c040a() {
    static PageFlashSpec s = [] {
        PageFlashSpec e{};
        e.part = "AT29C040A";
        e.cite_page = "Memory_Datasheets/09/AT29C040A.pdf p.2, p.9";
        e.cite_sdp = "Memory_Datasheets/09/AT29C040A.pdf p.10";
        e.cite_id = "Memory_Datasheets/09/AT29C040A.pdf p.12";
        e.cite_erase = "Memory_Datasheets/09/AT29C040A.pdf p.3, " NOTE_0550B " p.1";
        e.cite_lockout = "Memory_Datasheets/09/AT29C040A.pdf p.12 Boot Block Lockout";
        e.cite_hw_id = "Memory_Datasheets/09/AT29C040A.pdf p.5";
        e.size = 0x80000;
        e.page_size = 256;             /* p.2: A8-A18 */
        e.t_wc_us = 10000;             /* p.9 */
        e.t_blc_us = 150;              /* p.2, p.9 */
        e.t_load_end_us = 150;         /* p.2 */
        /* p.2: bytes not loaded read FFH; p.9 note 3, p.10 note 3:
         * indeterminate. The model takes FFH. */
        e.full_sector_required = false;
        e.t_protected_us = 10000;      /* p.3 */
        e.disable_takes_data = true;   /* p.10: LOAD DATA TO PAGE (256 BYTES) */
        e.t_ida_us = 10000;            /* p.12: PAUSE 10 mS */
        e.id_mask = 0x7FFFE;           /* p.12 note 2: A1-A18 = VIL */
        e.manufacturer_id = 0x1F;      /* p.5 note 4, p.12 note 5 */
        e.device_id = 0xA4;
        e.t_erase_us = 20000;          /* note p.1 */
        e.has_boot_blocks = true;      /* p.4 */
        e.boot_block_size = 0x4000;    /* p.4: 16K bytes each */
        e.t_lockout_us = 10000;        /* p.12: PAUSE 10 mS */
        e.has_vh = true;               /* p.5 note 3 */
        e.t_puw_us = 5000;
        e.cite_pu = "Memory_Datasheets/09/AT29C040A.pdf p.3 VCC power on delay, 5 ms (typical)";
        e.truth = at29_truth("Memory_Datasheets/09/AT29C040A.pdf p.5 Operating Modes", false, false);
        e.pinout = PINOUT_AT29C040A();
        return e;
    }();
    return s;
}

/* ---- The baseline parts of the family ------------------------------------ */

struct PageFlashPart {
    const char* name;
    const PageFlashSpec& (*spec)();
    uint16_t chip_id;      /* manufacturer << 8 | device */
    const char* id_cite;
    const char* lock_cite; /* the status of the lower boot block (nullptr: the part has none) */
};

static const PageFlashPart kPageFlashParts[] = {
    {"AT29C256", at29c256, 0x1FDC, "Memory_Datasheets/08/AT29C256.pdf p.10", nullptr},
    {"AT29C010A", at29c010a, 0x1FD5, "AT29C010A.pdf p.12 note 5", "AT29C010A.pdf p.4: FF = lockout on"},
    {"W29C020C", w29c020c, 0xDA45, "W29C020C.pdf p.8", "W29C020C.pdf p.8 note (4): FF = lockout on"},
    {"AT29C040A", at29c040a, 0x1FA4, "Memory_Datasheets/09/AT29C040A.pdf p.12",
     "Memory_Datasheets/09/AT29C040A.pdf p.4: FF = lockout on"},
};

}  // namespace ds
