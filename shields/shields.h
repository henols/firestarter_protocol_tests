/*
 * The electrical profiles of the RURP shield. Everything here comes from the
 * schematics and the KiCad board files, never from the firmware:
 *   - document/rurp_ctrl_reg_rev2.png (henols/firestarter): the Rev 2.x
 *     control latch U4 (74HC573). Q0 VPE_TO_VPP, Q1 A9_VPP_ENABLE, Q2
 *     VPE_ENABLE, Q3 P1_VPP_ENABLE and the A18 net (socket pin 1), Q4 A17
 *     (socket pin 30), Q5 A16 (socket pin 2), Q6 /RW (socket pin 31), Q7
 *     REG_DISABLE.
 *   - document/rurp_schematics_rev1.pdf: ~REG_DISABLE is the ~SHDN input of
 *     the MIC2288 regulator U1, so a high Q7 switches the regulator on. With
 *     the regulator off, +5 V feeds VPE through L1 and D1.
 *   - The bus-line number of each socket pin: pin_conversions[32] in
 *     firestarter_app firestarter/database.py, the host side of the pin-map
 *     contract (socket pin 1 = line 21, 2 = 16, 30 = 20, 31 = 22).
 *   - The KiCad files of AndersBNielsen/Relatively-Universal-ROM-Programmer,
 *     traced net by net: rev0 486f3d12, rev1 b84e9e0e, rev2 28e0239f, rev21
 *     50a6ea4b, rev23 c2bd1116. tools/kicad_nets.py prints the nets.
 *
 * The profiles have the routes on the board, not the jumper settings. A
 * socket pin gets a level when the board has a route to it. A jumper route
 * connects only to the pin of the part that needs it.
 *
 * Both generations: Q1 (A9_VPP_ENABLE) switches the rail onto socket pin 26
 * (A9), and Q2 (VPE_ENABLE) onto socket pin 24 (/OE).
 */

#pragma once

#include <stdint.h>

namespace ds {

/* The PHYSICAL bits of the control latch U4 (74HC573). Q1, Q2, Q3, Q6 and
 * Q7 are the same on every revision. The names give the Rev 2.x function
 * (document/rurp_ctrl_reg_rev2.png); kShields gives the Rev 0/1 one. */
static const uint8_t kQ0VpeToVpp = 0x01; /* VPE_TO_VPP: the drop resistor (Rev 0/1: also A16) */
static const uint8_t kQ1A9Vpp = 0x02;    /* A9_VPP_ENABLE: the rail onto A9 (socket pin 26) */
static const uint8_t kQ2VpeOe = 0x04;    /* VPE_ENABLE: the rail onto /OE (socket pin 24) */
static const uint8_t kQ3P1Vpp = 0x08;    /* P1_VPP_ENABLE: the rail onto the P1 node (Rev 2.x: also the A18 net) */
static const uint8_t kQ4A17 = 0x10;      /* A17: socket pin 30, bus line 20 */
static const uint8_t kQ5A16 = 0x20;      /* Rev 2.x A16: socket pin 2, bus line 16 (Rev 0/1: A18) */
static const uint8_t kQ6Rw = 0x40;       /* /RW: socket pin 31, bus line 22 */
static const uint8_t kQ7RegOn = 0x80;    /* ~REG_DISABLE: high = the regulator is on */

/* The bus line of each socket pin (index 1..32), 0xFF for a fixed net:
 * the same on every shield profile.
 * Memory_Datasheets/07/RURP_Rev2.3.kicad_sch and
 * Memory_Datasheets/07/RURP_Rev2.3.pdf show it.
 * Memory_Datasheets/07/RURP_Rev2.1.kicad_sch and
 * Memory_Datasheets/07/RURP_Rev2.1.pdf are the same. */
static const uint8_t kSocketLine[33] = {
    0xFF,
    21, 16, 15, 12, 7, 6, 5, 4, /* socket 1..8 */
    3, 2, 1, 0, 0xFF, 0xFF, 0xFF, 0xFF, /* socket 9..16 */
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 10, 0xFF, /* socket 17..24 */
    11, 9, 8, 13, 14, 20, 22, 0xFF, /* socket 25..32 */
};

/* The profiles. The revisions of one profile have the same socket nets.
 *   REV_0_1  Rev 0 and Rev 1. They differ only in the voltage ladder of the
 *            VPP measurement, which the socket does not model.
 *   REV_2_0  Rev 2.0 and Rev 2.1: JP4 has two poles (socket pins 1 and 3),
 *            and socket pin 25 is A11 only.
 *   REV_2_2  Rev 2.2 and Rev 2.3: JP4 has a third pole, socket pin 25. The
 *            repository has gerbers only for Rev 2.2: the profile takes the
 *            Rev 2.3 nets for it. */
enum Shield : uint8_t { SHIELD_REV_0_1, SHIELD_REV_2_0, SHIELD_REV_2_2 };
static const uint8_t kShieldCount = 3;

/* A set of socket pins: bit n is socket pin n. */
inline uint32_t socket_pins(uint8_t a, uint8_t b = 0, uint8_t c = 0) {
    return ((uint32_t)1 << a) | (b ? (uint32_t)1 << b : 0) | (c ? (uint32_t)1 << c : 0);
}

/* The routes of one profile, without the jumper settings. */
struct ShieldMap {
    Shield shield;
    const char* id;   /* the name on the command line and in the report */
    const char* name;
    /* The physical control bit of each latch-driven bus line. */
    uint8_t line16;   /* socket pin 2 */
    uint8_t line20;   /* socket pin 30 */
    uint8_t line21;   /* socket pin 1 */
    uint8_t line22;   /* socket pin 31 */
    /* The socket pins that the P1 node (Q8, switched by Q3) can reach. */
    uint32_t p1_route;
    /* True: the VCC pin of a 24-pin or 28-pin part follows a bus line (P28,
     * P30). False: a jumper can give it the +5 V rail. */
    bool switched_vcc;
};

static const ShieldMap kShields[kShieldCount] = {
    /* U4.19 Q0 = A16 and VPE_TO_VPP = U5.2. U4.14 Q5 = A18 = U5.1 (Rev 1:
     * through D33). Q3 drives only Q8, whose collector goes to JP3: socket
     * pin 1 or 3. JP1 and JP2 give socket pins 28 and 30 the +5 V rail. */
    {SHIELD_REV_0_1, "rev0-1", "Rev 0/1", kQ0VpeToVpp, kQ4A17, kQ5A16, kQ6Rw, socket_pins(1, 3), false},
    /* U4.14 Q5 = A16 = U5.2. U4.16 Q3 = P1_VPP_ENABLE = D33 anode = U5.1. The
     * P1 node: JP5 to socket pin 1, JP4 to socket pin 3. Socket pin 30 (P30)
     * is +5 V through Q9 and Q10 while A17 is high, else 0 V (R18 4k7).
     * Socket pin 28 (P28) is +5 V through Q11 and Q12 while A13 is high, else
     * 0 V (R27 4k7). */
    {SHIELD_REV_2_0, "rev2.0-2.1", "Rev 2.0/2.1", kQ5A16, kQ4A17, kQ3P1Vpp, kQ6Rw, socket_pins(1, 3), true},
    /* As Rev 2.0, and JP4 also to socket pin 25 (D34 cathode = U5.25). */
    {SHIELD_REV_2_2, "rev2.2-2.3", "Rev 2.2/2.3", kQ5A16, kQ4A17, kQ3P1Vpp, kQ6Rw, socket_pins(1, 3, 25), true},
};

inline const ShieldMap& shield_map(Shield s) {
    return kShields[s];
}

/* The bus line of a socket pin that the P1 node can reach, through its
 * Schottky diode (D33, D11, D34): the logic level of the pin while Q3 is
 * off. */
inline uint8_t p1_pin_line(uint8_t socket) {
    return socket == 1 ? 21 : (socket == 3 ? 15 : 11);
}

/* The latch bit that routes the rail to a socket pin on a shield: Q2 for
 * socket pin 24 (/OE, through Q6), Q3 for a pin in ShieldMap::p1_route (the
 * P1 node). 0: no route reaches that socket pin. */
inline uint8_t vpp_route(const ShieldMap& map, uint8_t socket) {
    if (socket == 24) return kQ2VpeOe;
    if (socket && (map.p1_route >> socket) & 1u) return kQ3P1Vpp;
    return 0;
}

/* Rev 2.x: the bus line that switches VCC onto socket pin 28 (P28: Q11 and
 * Q12 from A13, U3.14), the VCC pin of a 24-pin part. Socket pin 30 (P30, the
 * VCC pin of a 28-pin part) is switched by line 20 (Q9 and Q10 from A17). */
static const uint8_t kP28Line = 13;
static const uint8_t kP30Line = 20;

}  // namespace ds
