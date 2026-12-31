/*
 * What the host (henols/firestarter_app) sends to the firmware for each
 * baseline chip: the row of the chip database, with its pin map. These are
 * not datasheet values. The part in the socket is wired as its datasheet
 * shows, so a wrong pin map gives wrong data in the read and write tests.
 */

#pragma once

#include <stdint.h>
#include <string.h>

#include <initializer_list>

namespace ds {
namespace firestarter {

/* A pin map: the bus line of each pin of a part. */
static const int kMaxAddressLines = 20;
static const uint8_t kNoLine = 0xFF;

struct BusMap {
    uint8_t address_lines[kMaxAddressLines]; /* the bus line of A0, A1, ...; kNoLine after the last */
    uint8_t rw_line;                         /* /WE or /PGM */
    uint8_t vpp_line;                        /* the logic level of the VPP pin */
    uint32_t static_high_mask;               /* the bus lines that the host holds high */
};

/* `lines` lists the bus line of A0, A1, ... */
inline BusMap pin_map(std::initializer_list<uint8_t> lines, uint8_t rw_line = kNoLine, uint8_t vpp_line = kNoLine,
                      uint32_t static_high_mask = 0) {
    BusMap bus;
    memset(bus.address_lines, kNoLine, sizeof(bus.address_lines));
    int count = 0;
    for (uint8_t line : lines) {
        bus.address_lines[count++] = line;
    }
    bus.rw_line = rw_line;
    bus.vpp_line = vpp_line;
    bus.static_high_mask = static_high_mask;
    return bus;
}

/* The protocol numbers of the chip database. */
enum Protocol : uint8_t {
    P05_PAGE_FLASH = 0x05,
    P06_NOR_FLASH = 0x06,
    P07_EPROM_28PIN = 0x07,
    P08_EPROM_32PIN = 0x08,
    P0B_EPROM_24PIN = 0x0B,
    P0D_EEPROM_28C = 0x0D,
    P0E_SRAM_32PIN = 0x0E,
    P10_INTEL_FLASH = 0x10,
    P27_SRAM_24PIN = 0x27,
    P28_SRAM_28PIN = 0x28,
    P29_SRAM_32PIN = 0x29,
};

/* The options that the host sends with a command. */
enum Option : uint16_t {
    OPT_NONE = 0,
    OPT_CAN_ERASE = 1 << 0,       /* the row is electrically erasable */
    OPT_SKIP_SDP_UNLOCK = 1 << 1, /* the row has no software data protection */
    OPT_UNLOCK_555 = 1 << 2,      /* the part decodes the unlock cycles at 555h and 2AAh */
    OPT_MARGIN_MODE = 1 << 3,     /* the programming flowchart sets and resets MARGIN MODE */
};

/* The pin map of a row. */
struct HostRow {
    const char* chip;   /* the name that the CLI resolves */
    const char* pinout; /* the pinout key of the row */
    uint8_t pins;
    uint32_t size;
    BusMap bus;
};

/* M2716, M2716M (INTEL): DIP24_2716, 24 pins, 2048 bytes */
static const HostRow HOST_2716 = {"M2716@INTEL", "DIP24_2716", 24, 0x800,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, 0xFF, 0x0B, 0x2000u)};

/* 2732A, M2732A (INTEL): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_2732A = {"2732A", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* 2732, M2732 (INTEL): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_M2732 = {"M2732", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* 2732A, M2732A (INTEL): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_M2732A = {"M2732A@INTEL", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* MBM2732 (FUJITSU): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_MBM2732 = {"MBM2732", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* MBM2732A (FUJITSU): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_MBM2732A = {"MBM2732A", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* NMC2732 (NSC): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_NMC2732 = {"NMC2732@NSC", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* NMC27C32, NMC27C32E (FAIRCHILD): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_NMC27C32 = {"NMC27C32", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* NMC27C32EH, NMC27C32H (FAIRCHILD): DIP24_2732, 24 pins, 4096 bytes */
static const HostRow HOST_NMC27C32H = {"NMC27C32H", "DIP24_2732", 24, 0x1000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, 0xFF, 0xFF, 0x2000u)};

/* AM27C040 (AMD): DIP32_STD, 32 pins, 524288 bytes */
static const HostRow HOST_AM27C040 = {"AM27C040", "DIP32_STD", 32, 0x80000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 22}, 0xFF, 0x15, 0x0u)};

/* AM27C256 (AMD): DIP28_27256, 28 pins, 32768 bytes */
static const HostRow HOST_AM27C256 = {"AM27C256", "DIP28_27256", 28, 0x8000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}, 0xFF, 0x0F, 0x0u)};

/* AM29F002BT, AM29F002T (AMD): DIP32_29F002, 32 pins, 262144 bytes */
static const HostRow HOST_AM29F002BT = {"AM29F002BT", "DIP32_29F002", 32, 0x40000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20}, 0x16, 0xFF, 0x200000u)};

/* AM29F040, AM29F040B (AMD): DIP32_SST39SF040, 32 pins, 524288 bytes */
static const HostRow HOST_AM29F040B = {"AM29F040B", "DIP32_SST39SF040", 32, 0x80000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 21}, 0x16, 0xFF, 0x0u)};

/* AT28C010, AT28C010E (ATMEL): DIP32_28C040, 32 pins, 131072 bytes */
static const HostRow HOST_AT28C010 = {"AT28C010", "DIP32_28C040", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 0x16, 0xFF, 0x0u)};

/* AT28C16, AT28HC16, AT28HC16L (ATMEL): DIP24_2816, 24 pins, 2048 bytes */
static const HostRow HOST_AT28C16 = {"AT28C16", "DIP24_2816", 24, 0x800,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, 0x0B, 0xFF, 0x2000u)};

/* AT28C256, AT28C256E, AT28C256F, AT28HC256, AT28HC256E, AT28HC256F, AT28HC256L (ATMEL):
 * DIP28_28C256, 28 pins, 32768 bytes */
static const HostRow HOST_AT28C256 = {"AT28C256", "DIP28_28C256", 28, 0x8000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15}, 0x0E, 0xFF, 0x0u)};

/* AT28C64B, AT28HC64B, AT28HC64BF (ATMEL): DIP28_28C64, 28 pins, 8192 bytes */
static const HostRow HOST_AT28C64B = {"AT28C64B", "DIP28_28C64", 28, 0x2000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, 0x0E, 0xFF, 0x0u)};

/* AT29C010A (ATMEL): DIP32_SST39SF040, 32 pins, 131072 bytes */
static const HostRow HOST_AT29C010A = {"AT29C010A", "DIP32_SST39SF040", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 0x16, 0xFF, 0x0u)};

/* AT29C040A (ATMEL): DIP32_SST39SF040, 32 pins, 524288 bytes */
static const HostRow HOST_AT29C040A = {"AT29C040A", "DIP32_SST39SF040", 32, 0x80000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 21}, 0x16, 0xFF, 0x0u)};

/* AT29C256 (ATMEL): DIP28_AT29C256, 28 pins, 32768 bytes */
static const HostRow HOST_AT29C256 = {"AT29C256", "DIP28_AT29C256", 28, 0x8000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14}, 0x0F, 0xFF, 0x0u)};

/* DS1245AB(RW), DS1245Y(RW) (DALLAS): DIP32_NVRAM_128K, 32 pins, 131072 bytes */
static const HostRow HOST_DS1245AB = {"DS1245AB(RW)", "DIP32_NVRAM_128K", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 22, 16}, 0x0E, 0xFF, 0x0u)};

/* FM1608 (RAMTRON): DIP28_NVRAM_8K, 28 pins, 8192 bytes */
static const HostRow HOST_FM1608 = {"FM1608", "DIP28_NVRAM_8K", 28, 0x2000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, 0x0E, 0xFF, 0x0u)};

/* 6116 (Standard SRAM): DIP24_6116, 24 pins, 2048 bytes */
static const HostRow HOST_HM6116 = {"6116", "DIP24_6116", 24, 0x800,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, 0x0B, 0xFF, 0x2000u)};

/* 61256, 62256 (Standard SRAM): DIP28_28C256, 28 pins, 32768 bytes */
static const HostRow HOST_HM62256B = {"62256", "DIP28_28C256", 28, 0x8000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15}, 0x0E, 0xFF, 0x0u)};

/* 628128 (Standard SRAM): DIP32_SRAM_CS2, 32 pins, 131072 bytes */
static const HostRow HOST_HM628128D = {"628128", "DIP32_SRAM_CS2", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 22, 16}, 0x0E, 0xFF, 0x100000u)};

/* 2764A (INTEL): DIP28_2764, 28 pins, 8192 bytes */
static const HostRow HOST_I2764A = {"2764A", "DIP28_2764", 28, 0x2000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, 0x0E, 0x0F, 0x0u)};

/* M27C1001, M27V101 (SGS-THOMSON): DIP32_27C020, 32 pins, 131072 bytes */
static const HostRow HOST_M27C1001 = {"M27C1001", "DIP32_27C020", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 0x16, 0x15, 0x0u)};

/* M27C512, M27V512 (SGS-THOMSON): DIP28_27512, 28 pins, 65536 bytes */
static const HostRow HOST_M27C512 = {"M27C512", "DIP28_27512", 28, 0x10000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, 0xFF, 0xFF, 0x0u)};

/* M27C801 (SGS-THOMSON): DIP32_27C801, 32 pins, 1048576 bytes */
static const HostRow HOST_M27C801 = {"M27C801", "DIP32_27C801", 32, 0x100000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 22, 21}, 0xFF, 0xFF, 0x0u)};

/* P28F001BX-T (INTEL): DIP32_28F001BX, 32 pins, 131072 bytes */
static const HostRow HOST_P28F001BX_T = {"P28F001BX-T", "DIP32_28F001BX", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 0x16, 0x15, 0x100000u)};

/* P28F010 (INTEL): DIP32_28F020, 32 pins, 131072 bytes */
static const HostRow HOST_P28F010 = {"P28F010", "DIP32_28F020", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 0x16, 0x15, 0x0u)};

/* SST39SF010, SST39SF010A (SST): DIP32_SST39SF040, 32 pins, 131072 bytes */
static const HostRow HOST_SST39SF010A = {"SST39SF010A", "DIP32_SST39SF040", 32, 0x20000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}, 0x16, 0xFF, 0x0u)};

/* SST39SF040 (SST): DIP32_SST39SF040, 32 pins, 524288 bytes */
static const HostRow HOST_SST39SF040 = {"SST39SF040", "DIP32_SST39SF040", 32, 0x80000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 21}, 0x16, 0xFF, 0x0u)};

/* W27C02, W27C020, W27E02, W27E020, W27L02 (WINBOND): DIP32_27C020, 32 pins, 262144 bytes */
static const HostRow HOST_W27C020 = {"W27C020", "DIP32_27C020", 32, 0x40000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20}, 0x16, 0x15, 0x0u)};

/* W27C512, W27E512 (WINBOND): DIP28_27512, 28 pins, 65536 bytes */
static const HostRow HOST_W27C512 = {"W27C512", "DIP28_27512", 28, 0x10000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, 0xFF, 0xFF, 0x0u)};

/* W29C020, W29C020C, W29C022 (WINBOND): DIP32_SST39SF040, 32 pins, 262144 bytes */
static const HostRow HOST_W29C020C = {"W29C020C", "DIP32_SST39SF040", 32, 0x40000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20}, 0x16, 0xFF, 0x0u)};

/* X2864AP (XICOR): DIP28_28C64, 28 pins, 8192 bytes */
static const HostRow HOST_X2864A = {"X2864AP", "DIP28_28C64", 28, 0x2000,
    pin_map({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, 0x0E, 0xFF, 0x0u)};

/* One row of the chip database, for a baseline chip. */
struct Row {
    const char* name;       /* the name of the part in chips/ */
    uint8_t protocol;
    const HostRow& pins;
    uint16_t options;       /* the options of the row */
    uint16_t erase_options; /* the options of an erase command */
    uint16_t vpp_mv;        /* 0: none */
    uint32_t pulse_us;      /* 0: the default of the handler */
    uint16_t page_size;     /* 0: none */
    uint16_t chip_id;       /* 0: none */
};

/* The host clears can-erase for protocol 0x05, and sets it for the erase
 * command only. The host never sets it for the
 * DIP24_2816 pinout (AT28C16). */
static const Row kRows[] = {
    {"AT29C256", P05_PAGE_FLASH, HOST_AT29C256, OPT_NONE, OPT_CAN_ERASE, 0, 0, 64, 0x1FDC},
    {"AT29C010A", P05_PAGE_FLASH, HOST_AT29C010A, OPT_NONE, OPT_CAN_ERASE, 0, 0, 128, 0x1FD5},
    {"W29C020C", P05_PAGE_FLASH, HOST_W29C020C, OPT_NONE, OPT_CAN_ERASE, 0, 0, 128, 0xDA45},
    {"AT29C040A", P05_PAGE_FLASH, HOST_AT29C040A, OPT_NONE, OPT_CAN_ERASE, 0, 0, 256, 0x1FA4},
    {"SST39SF010A", P06_NOR_FLASH, HOST_SST39SF010A, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 0, 0xBFB5},
    {"AM29F002BT", P06_NOR_FLASH, HOST_AM29F002BT, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 0, 0x01B0},
    {"SST39SF040", P06_NOR_FLASH, HOST_SST39SF040, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 0, 0xBFB7},
    {"AM29F040B", P06_NOR_FLASH, HOST_AM29F040B, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 0, 0x01A4},
    {"I2764A", P07_EPROM_28PIN, HOST_I2764A, OPT_NONE, OPT_NONE, 12000, 1000, 0, 0x8908},
    {"AM27C256", P07_EPROM_28PIN, HOST_AM27C256, OPT_NONE, OPT_NONE, 13000, 100, 0, 0x0110},
    {"M27C512", P07_EPROM_28PIN, HOST_M27C512, OPT_MARGIN_MODE, OPT_NONE, 12500, 100, 0, 0x203D},
    {"W27C512", P07_EPROM_28PIN, HOST_W27C512, OPT_CAN_ERASE, OPT_CAN_ERASE, 12000, 100, 0, 0xDA08},
    {"M27C1001", P08_EPROM_32PIN, HOST_M27C1001, OPT_NONE, OPT_NONE, 13000, 100, 0, 0x2005},
    {"W27C020", P08_EPROM_32PIN, HOST_W27C020, OPT_CAN_ERASE, OPT_CAN_ERASE, 12000, 100, 0, 0xDA85},
    {"AM27C040", P08_EPROM_32PIN, HOST_AM27C040, OPT_NONE, OPT_NONE, 13000, 100, 0, 0x019B},
    {"M27C801", P08_EPROM_32PIN, HOST_M27C801, OPT_MARGIN_MODE, OPT_NONE, 12500, 50, 0, 0x2042},
    {"2716", P0B_EPROM_24PIN, HOST_2716, OPT_NONE, OPT_NONE, 25000, 500, 0, 0},
    {"2732A", P0B_EPROM_24PIN, HOST_2732A, OPT_NONE, OPT_NONE, 21000, 50000, 0, 0},
    {"M2732", P0B_EPROM_24PIN, HOST_M2732, OPT_NONE, OPT_NONE, 25000, 50000, 0, 0},
    {"M2732A", P0B_EPROM_24PIN, HOST_M2732A, OPT_NONE, OPT_NONE, 21000, 50000, 0, 0},
    {"MBM2732", P0B_EPROM_24PIN, HOST_MBM2732, OPT_NONE, OPT_NONE, 25000, 50000, 0, 0},
    {"MBM2732A", P0B_EPROM_24PIN, HOST_MBM2732A, OPT_NONE, OPT_NONE, 21000, 50000, 0, 0},
    {"NMC2732", P0B_EPROM_24PIN, HOST_NMC2732, OPT_NONE, OPT_NONE, 25000, 50000, 0, 0},
    {"NMC27C32", P0B_EPROM_24PIN, HOST_NMC27C32, OPT_NONE, OPT_NONE, 25000, 50000, 0, 0},
    {"NMC27C32H", P0B_EPROM_24PIN, HOST_NMC27C32H, OPT_NONE, OPT_NONE, 25000, 10000, 0, 0},
    {"AT28C16", P0D_EEPROM_28C, HOST_AT28C16, OPT_SKIP_SDP_UNLOCK, OPT_SKIP_SDP_UNLOCK, 0, 0, 1, 0},
    {"AT28C64B", P0D_EEPROM_28C, HOST_AT28C64B, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 64, 0},
    {"X2864A", P0D_EEPROM_28C, HOST_X2864A, OPT_CAN_ERASE | OPT_SKIP_SDP_UNLOCK, OPT_CAN_ERASE, 0, 0, 16, 0},
    {"AT28C256", P0D_EEPROM_28C, HOST_AT28C256, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 64, 0},
    {"AT28C010", P0D_EEPROM_28C, HOST_AT28C010, OPT_CAN_ERASE, OPT_CAN_ERASE, 0, 0, 128, 0},
    {"P28F010", P10_INTEL_FLASH, HOST_P28F010, OPT_CAN_ERASE, OPT_CAN_ERASE, 12000, 0, 0, 0x89B4},
    {"P28F001BX_T", P10_INTEL_FLASH, HOST_P28F001BX_T, OPT_CAN_ERASE, OPT_CAN_ERASE, 12000, 0, 0, 0x8994},
    {"DS1245AB", P0E_SRAM_32PIN, HOST_DS1245AB, OPT_NONE, OPT_NONE, 0, 0, 0, 0},
    {"HM6116", P27_SRAM_24PIN, HOST_HM6116, OPT_NONE, OPT_NONE, 0, 0, 0, 0},
    {"FM1608", P28_SRAM_28PIN, HOST_FM1608, OPT_NONE, OPT_NONE, 0, 0, 0, 0},
    {"HM62256B", P28_SRAM_28PIN, HOST_HM62256B, OPT_NONE, OPT_NONE, 0, 0, 0, 0},
    {"HM628128D", P29_SRAM_32PIN, HOST_HM628128D, OPT_NONE, OPT_NONE, 0, 0, 0, 0},
};

}  // namespace firestarter
}  // namespace ds
