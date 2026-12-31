/* The DIP pinouts of the parts, as their datasheets draw them. */

#pragma once

#include "../socket/pinout.h"

namespace ds {

/* Memory_Datasheets/47/AM27C040.pdf p.2 CONNECTION DIAGRAMS (DIP) */
inline Pinout PINOUT_AM27C040() {
    return {"Memory_Datasheets/47/AM27C040.pdf p.2 CONNECTION DIAGRAMS (DIP)",
            32,
            {
                "VPP", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE/PGM", "A10", "OE",
                "A11", "A9", "A8", "A13", "A14", "A17", "A18", "VCC",
            },
            0};
}

/* Memory_Datasheets/18/AM27C256.pdf p.2 CONNECTION DIAGRAMS (DIP) */
inline Pinout PINOUT_AM27C256() {
    return {"Memory_Datasheets/18/AM27C256.pdf p.2 CONNECTION DIAGRAMS (DIP)",
            28,
            {
                "VPP", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "A13", "A14", "VCC",
            },
            0};
}

/* AM29F002B.pdf p.6 Connection Diagrams (PDIP) */
inline Pinout PINOUT_AM29F002BT() {
    return {"AM29F002B.pdf p.6 Connection Diagrams (PDIP)",
            32,
            {
                "RESET", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0",
                "DQ0", "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE",
                "A11", "A9", "A8", "A13", "A14", "A17", "WE", "VCC",
            },
            0};
}

/* AM29F040B.pdf p.4 Connection Diagrams (PDIP) */
inline Pinout PINOUT_AM29F040B() {
    return {"AM29F040B.pdf p.4 Connection Diagrams (PDIP)",
            32,
            {
                "A18", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "A17", "WE", "VCC",
            },
            0};
}

/* AT28C010, AT28C010E: Memory_Datasheets/31/AT28C010.pdf p.1 Pin Configurations (PDIP); CAT28C010: Memory_Datasheets/48/CAT28C010.pdf p.2 Pin Configuration (DIP Package); M28010: Memory_Datasheets/48/M28010.pdf p.2 Figure 2A DIP Connections, DU at pins 1 and 30; WME128K8: Memory_Datasheets/48/WME128K8.pdf p.1 Figure 1 Pin Configuration (32 DIP) */
inline Pinout PINOUT_AT28C010() {
    return {"AT28C010, AT28C010E: Memory_Datasheets/31/AT28C010.pdf p.1 Pin Configurations (PDIP); CAT28C010: Memory_Datasheets/48/CAT28C010.pdf p.2 Pin Configuration (DIP Package); M28010: Memory_Datasheets/48/M28010.pdf p.2 Figure 2A DIP Connections, DU at pins 1 and 30; WME128K8: Memory_Datasheets/48/WME128K8.pdf p.1 Figure 1 Pin Configuration (32 DIP)",
            32,
            {
                "NC", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "NC", "WE", "VCC",
            },
            0};
}

/* AT28C16, AT28C16E: Memory_Datasheets/32/AT28C16.pdf p.1 Pin Configurations (PDIP, SOIC); AT28C16F: Memory_Datasheets/48/AT28C16F.pdf p.1 Pin Configurations; CAT28C16A: Memory_Datasheets/48/CAT28C16A.pdf p.2 Pin Configuration (DIP Package) */
inline Pinout PINOUT_AT28C16() {
    return {"AT28C16, AT28C16E: Memory_Datasheets/32/AT28C16.pdf p.1 Pin Configurations (PDIP, SOIC); AT28C16F: Memory_Datasheets/48/AT28C16F.pdf p.1 Pin Configurations; CAT28C16A: Memory_Datasheets/48/CAT28C16A.pdf p.2 Pin Configuration (DIP Package)",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "WE", "A9", "A8", "VCC",
            },
            0};
}

/* AT28C256, AT28C256E, AT28C256F: AT28C256.pdf p.4 1. Package Types (28-Lead PDIP/SOIC); HN58C256AP: Memory_Datasheets/48/HN58C256A.pdf p.3 Pin Arrangement (HN58C256AP); M28256: Memory_Datasheets/48/M28256.pdf p.2 Figure 2A DIP Pin Connections; UPD28C256: Memory_Datasheets/48/UPD28C256.pdf p.1 Pin Configuration (28-Pin Plastic DIP) */
inline Pinout PINOUT_AT28C256() {
    return {"AT28C256, AT28C256E, AT28C256F: AT28C256.pdf p.4 1. Package Types (28-Lead PDIP/SOIC); HN58C256AP: Memory_Datasheets/48/HN58C256A.pdf p.3 Pin Arrangement (HN58C256AP); M28256: Memory_Datasheets/48/M28256.pdf p.2 Figure 2A DIP Pin Connections; UPD28C256: Memory_Datasheets/48/UPD28C256.pdf p.1 Pin Configuration (28-Pin Plastic DIP)",
            28,
            {
                "A14", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "A13", "WE", "VCC",
            },
            0};
}

/* AT28C64B.pdf p.2 2.1 28-lead PDIP */
inline Pinout PINOUT_AT28C64B() {
    return {"AT28C64B.pdf p.2 2.1 28-lead PDIP",
            28,
            {
                "NC", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "NC", "WE", "VCC",
            },
            0};
}

/* AT29C010A.pdf p.1 Pin Configurations (DIP Top View) */
inline Pinout PINOUT_AT29C010A() {
    return {"AT29C010A.pdf p.1 Pin Configurations (DIP Top View)",
            32,
            {
                "NC", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "NC", "WE", "VCC",
            },
            0};
}

/* Memory_Datasheets/09/AT29C040A.pdf p.1 Pin Configurations (DIP Top View) */
inline Pinout PINOUT_AT29C040A() {
    return {"Memory_Datasheets/09/AT29C040A.pdf p.1 Pin Configurations (DIP Top View)",
            32,
            {
                "A18", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "A17", "WE", "VCC",
            },
            0};
}

/* Memory_Datasheets/08/AT29C256.pdf p.1 Pin Configurations (DIP Top View) */
inline Pinout PINOUT_AT29C256() {
    return {"Memory_Datasheets/08/AT29C256.pdf p.1 Pin Configurations (DIP Top View)",
            28,
            {
                "WE", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "A13", "A14", "VCC",
            },
            0};
}

/* Memory_Datasheets/02/DS1245Y-AB.pdf p.1 PIN ASSIGNMENT (32-pin encapsulated package) */
inline Pinout PINOUT_DS1245AB() {
    return {"Memory_Datasheets/02/DS1245Y-AB.pdf p.1 PIN ASSIGNMENT (32-pin encapsulated package)",
            32,
            {
                "NC", "A16", "A14", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "WE", "NC", "A15", "VCC",
            },
            0};
}

/* Memory_Datasheets/40/FM1608.pdf p.1 Pin Configuration, p.2 Pin Description */
inline Pinout PINOUT_FM1608() {
    return {"Memory_Datasheets/40/FM1608.pdf p.1 Pin Configuration, p.2 Pin Description",
            28,
            {
                "NC", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "NC", "WE", "VCC",
            },
            0};
}

/* Memory_Datasheets/38/HM62256B.pdf p.2 Pin Arrangement (HM62256BLP/BLFP/BLSP) */
inline Pinout PINOUT_HM62256B() {
    return {"Memory_Datasheets/38/HM62256B.pdf p.2 Pin Arrangement (HM62256BLP/BLFP/BLSP)",
            28,
            {
                "A14", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "A13", "WE", "VCC",
            },
            0};
}

/* Memory_Datasheets/03/HM628128D.pdf p.3 Pin Arrangement (32-pin DIP/SOP) */
inline Pinout PINOUT_HM628128D() {
    return {"Memory_Datasheets/03/HM628128D.pdf p.3 Pin Arrangement (32-pin DIP/SOP)",
            32,
            {
                "NC", "A16", "A14", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "WE", "CS2", "A15", "VCC",
            },
            0};
}

/* 2716.pdf p.1 Figure 1 Pin Configuration */
inline Pinout PINOUT_I2716() {
    return {"2716.pdf p.1 Figure 1 Pin Configuration",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "VPP", "A9", "A8", "VCC",
            },
            0};
}

/* 2732A.pdf p.1 Figure 2 Pin Configuration */
inline Pinout PINOUT_I2732A() {
    return {"2732A.pdf p.1 Figure 2 Pin Configuration",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8", "VCC",
            },
            0};
}

/* Memory_Datasheets/47/M2732A_INTEL.pdf p.1 Figure 2 Configuration */
inline Pinout PINOUT_M2732A_INTEL() {
    return {"Memory_Datasheets/47/M2732A_INTEL.pdf p.1 Figure 2 Configuration",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8", "VCC",
            },
            0};
}

/* Memory_Datasheets/30/MBM2732.pdf p.1 PIN ASSIGNMENT */
inline Pinout PINOUT_MBM2732() {
    return {"Memory_Datasheets/30/MBM2732.pdf p.1 PIN ASSIGNMENT",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8", "VCC",
            },
            0};
}

/* Memory_Datasheets/47/MBM2732A.pdf p.1 PIN ASSIGNMENT */
inline Pinout PINOUT_MBM2732A() {
    return {"Memory_Datasheets/47/MBM2732A.pdf p.1 PIN ASSIGNMENT",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8", "VCC",
            },
            0};
}

/* Memory_Datasheets/47/NMC2732.pdf p.1 Dual-In-Line Package */
inline Pinout PINOUT_NMC2732() {
    return {"Memory_Datasheets/47/NMC2732.pdf p.1 Dual-In-Line Package",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8", "VCC",
            },
            0};
}

/* Memory_Datasheets/47/NMC27C32.pdf p.2 Connection Diagram */
inline Pinout PINOUT_NMC27C32() {
    return {"Memory_Datasheets/47/NMC27C32.pdf p.2 Connection Diagram",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND", "DQ3",
                "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8", "VCC",
            },
            0};
}

/* 2764A.pdf p.1 Figure 2 Pin Configurations */
inline Pinout PINOUT_I2764A() {
    return {"2764A.pdf p.1 Figure 2 Pin Configurations",
            28,
            {
                "VPP", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "NC", "PGM", "VCC",
            },
            0};
}

/* M27C1001.pdf p.6 Figure 2 DIP Connections */
inline Pinout PINOUT_M27C1001() {
    return {"M27C1001.pdf p.6 Figure 2 DIP Connections",
            32,
            {
                "VPP", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "NC", "PGM", "VCC",
            },
            0};
}

/* M27C512.pdf p.4 Figure 2 DIP connections */
inline Pinout PINOUT_M27C512() {
    return {"M27C512.pdf p.4 Figure 2 DIP connections",
            28,
            {
                "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8",
                "A13", "A14", "VCC",
            },
            0};
}

/* Memory_Datasheets/23/M27C801.pdf p.2 Figure 2A DIP Connections */
inline Pinout PINOUT_M27C801() {
    return {"Memory_Datasheets/23/M27C801.pdf p.2 Figure 2A DIP Connections",
            32,
            {
                "A19", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP",
                "A11", "A9", "A8", "A13", "A14", "A17", "A18", "VCC",
            },
            0};
}

/* 28F001BX.pdf p.8 Figure 2 DIP Pin Configuration (32-pin PDIP) */
inline Pinout PINOUT_P28F001BX_T() {
    return {"28F001BX.pdf p.8 Figure 2 DIP Pin Configuration (32-pin PDIP)",
            32,
            {
                "VPP", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "RP", "WE", "VCC",
            },
            0};
}

/* 28F010.pdf p.3 Figure 2 Pin Configurations (32-lead PDIP) */
inline Pinout PINOUT_P28F010() {
    return {"28F010.pdf p.3 Figure 2 Pin Configurations (32-lead PDIP)",
            32,
            {
                "VPP", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "NC", "WE", "VCC",
            },
            0};
}

/* SST39SF0x0A.pdf p.3 Figure 2-1 (32-lead PDIP) */
inline Pinout PINOUT_SST39SF010A() {
    return {"SST39SF0x0A.pdf p.3 Figure 2-1 (32-lead PDIP)",
            32,
            {
                "NC", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "NC", "WE", "VCC",
            },
            0};
}

/* SST39SF0x0A.pdf p.3 Figure 2-1 (32-lead PDIP) */
inline Pinout PINOUT_SST39SF040() {
    return {"SST39SF0x0A.pdf p.3 Figure 2-1 (32-lead PDIP)",
            32,
            {
                "A18", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "A17", "WE", "VCC",
            },
            0};
}

/* Memory_Datasheets/47/W27C020.pdf p.1 Pin Configurations (32-pin DIP) */
inline Pinout PINOUT_W27C020() {
    return {"Memory_Datasheets/47/W27C020.pdf p.1 Pin Configurations (32-pin DIP)",
            32,
            {
                "VPP", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "A17", "PGM", "VCC",
            },
            0};
}

/* W27C512.pdf p.1 PIN CONFIGURATIONS (28-pin DIP) */
inline Pinout PINOUT_W27C512() {
    return {"W27C512.pdf p.1 PIN CONFIGURATIONS (28-pin DIP)",
            28,
            {
                "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE/VPP", "A11", "A9", "A8",
                "A13", "A14", "VCC",
            },
            0};
}

/* W29C020C.pdf p.2 Pin Configurations (32-pin DIP) */
inline Pinout PINOUT_W29C020C() {
    return {"W29C020C.pdf p.2 Pin Configurations (32-pin DIP)",
            32,
            {
                "NC", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0",
                "DQ1", "DQ2", "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11",
                "A9", "A8", "A13", "A14", "A17", "WE", "VCC",
            },
            0};
}

/* X2864A.pdf p.1 (3-41) Pin Configurations (DIP) */
inline Pinout PINOUT_X2864A() {
    return {"X2864A.pdf p.1 (3-41) Pin Configurations (DIP)",
            28,
            {
                "NC", "A12", "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2",
                "GND", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8",
                "NC", "WE", "VCC",
            },
            0};
}

/* Memory_Datasheets/01/HM6116.pdf has no pin drawing. This is the JEDEC
 * 2K x 8 pinout; the type 6116 in rust/config/json/chip-types.json of
 * piersfinlayson/one-rom gives the same pins. */
inline Pinout PINOUT_HM6116() {
    return {"JEDEC 2K x 8 static RAM, 24-pin DIP",
            24,
            {
                "A7", "A6", "A5", "A4", "A3", "A2", "A1", "A0", "DQ0", "DQ1", "DQ2", "GND",
                "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "WE", "A9", "A8", "VCC",
            },
            0};
}

}  // namespace ds
