/*
 * Self-tests of the 28C EEPROM model (chips/eeprom28c.h) with the
 * specs of eeprom28c_parts.h. A pin driver (socket/pin_driver.h) plays each
 * waveform as the datasheet draws it.
 *
 * For each row of the feature matrix, a reference test does the function as
 * the datasheet shows: the model records no violation and gives the
 * documented result. For each rule(...) call of the model, a negative test
 * breaks that one rule: it fires, with its page.
 */

#include <unity.h>

#include <string.h>

#include "../chips/eeprom28c_parts.h"
#include "../socket/pin_driver.h"
#include "selftest.h"

using namespace ds;

namespace {

struct Bench {
    explicit Bench(const Eeprom28Spec& spec) : s(spec), c(spec), d(c, false) {}
    const Eeprom28Spec& s;
    Eeprom28 c;
    PinDriver d;

    /* A /CE-controlled byte (/WE low first, a 1 us /CE pulse), then 1 us. */
    void byte(uint32_t a, uint8_t v) {
        d.write(a, v);
        d.wait(1);
    }
    /* A /WE-controlled byte: /CE low, a /WE pulse of `pulse` us, /CE high,
     * then 1 us. */
    void we_byte(uint32_t a, uint8_t v, uint64_t pulse = 1) {
        d.address(a);
        d.data(v);
        d.ce(true);
        d.we(true);
        d.wait(pulse);
        d.we(false);
        d.ce(false);
        d.wait(1);
    }
    /* The load ends after t_BLC, then the cycle runs for t_WC. The model
     * moves to that time (idle()). */
    void wait_cycle() {
        d.wait(s.t_blc_us + s.t_wc_us);
        c.idle(d.t);
    }
    /* A read: /CE and /OE low, then high. */
    uint8_t read(uint32_t a) {
        d.release();
        d.address(a);
        d.ce(true);
        d.oe(true);
        const uint8_t v = d.read();
        d.oe(false);
        d.ce(false);
        return v;
    }
    void sdp_enable_code() {
        byte(0x5555, 0xAA);
        byte(0x2AAA, 0x55);
        byte(0x5555, 0xA0);
    }
    void sdp_disable_code() {
        byte(0x5555, 0xAA);
        byte(0x2AAA, 0x55);
        byte(0x5555, 0x80);
        byte(0x5555, 0xAA);
        byte(0x2AAA, 0x55);
        byte(0x5555, 0x20);
    }
    void erase_code() {
        byte(0x5555, 0xAA);
        byte(0x2AAA, 0x55);
        byte(0x5555, 0x80);
        byte(0x5555, 0xAA);
        byte(0x2AAA, 0x55);
        byte(0x5555, 0x10);
    }
    /* The chip erase with /OE at VH: /CE low, /OE to `vh`, tS, /WE low for
     * tW, /WE high, tH, /OE back. */
    void hv_erase(Level vh, uint64_t ts, uint64_t tw, uint64_t th) {
        d.ce(true);
        d.oe_hv(vh);
        d.wait(ts);
        d.we(true);
        d.wait(tw);
        d.we(false);
        d.wait(th);
        d.oe_hv(LOGIC_LOW);
        d.ce(false);
    }
};

}  // namespace

/* ------------------------------------------------------------- AT28C256 */

/* AT28C256.pdf p.10 READ and p.11 Table 6-1: data out with /CE and /OE low and
 * /WE high, high impedance otherwise. */
void test_at28c256_read(void) {
    Bench b(at28c256());
    b.c.mem[0x1234] = 0xA5;
    TEST_ASSERT_EQUAL_HEX8(0xA5, b.read(0x1234));
    b.d.ce(true);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.d.read(), "/OE high: outputs off");
    b.d.oe(true);
    b.d.we(true);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.d.read(), "/WE low: outputs off");
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10 BYTE WRITE and p.13 6.7.1: a /WE pulse with /CE low. The
 * write times itself to completion. */
void test_at28c256_byte_write_we_controlled(void) {
    Bench b(at28c256());
    b.we_byte(0x0100, 0x3C);
    TEST_ASSERT_FALSE(b.c.idle(b.d.t));
    b.wait_cycle();
    TEST_ASSERT_TRUE(b.c.idle(b.d.t));
    TEST_ASSERT_EQUAL_HEX8(0x3C, b.c.mem[0x0100]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.14 6.7.2: a /CE pulse with /WE low. */
void test_at28c256_byte_write_ce_controlled(void) {
    Bench b(at28c256());
    b.byte(0x0100, 0x3C);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x3C, b.c.mem[0x0100]);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10 PAGE WRITE: 1 to 64 bytes with the same A6-A14, in any
 * order, and a byte "may be altered within the same load period". One
 * internal programming period. */
void test_at28c256_page_write(void) {
    Bench b(at28c256());
    for (int i = 63; i >= 0; i--) {
        b.byte(0x0040 + (uint32_t)i, (uint8_t)(0x80 + i));
    }
    b.byte(0x0045, 0x22);
    b.wait_cycle();
    for (int i = 0; i < 64; i++) {
        TEST_ASSERT_EQUAL_HEX8(i == 5 ? 0x22 : 0x80 + i, b.c.mem[0x0040 + (uint32_t)i]);
    }
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x003F]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0080]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10 HARDWARE PROTECTION: /OE low inhibits a write. */
void test_at28c256_write_inhibit_with_oe_low(void) {
    Bench b(at28c256());
    b.d.address(0x0100);
    b.d.data(0x3C);
    b.d.oe(true);
    b.d.ce(true);
    b.d.we(true);
    b.d.wait(1);
    b.d.we(false);
    b.d.ce(false);
    b.d.oe(false);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0100]);
    TEST_ASSERT_EQUAL_UINT32(0, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10 DATA POLLING: during the write a read of the last byte
 * gives the complement on I/O7; "DATA Polling may begin at any time". After
 * the cycle, true data. */
void test_at28c256_data_polling(void) {
    Bench b(at28c256());
    b.byte(0x0200, 0x80);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x0200) & 0x80);
    b.d.wait(b.s.t_blc_us + 10);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x0200) & 0x80);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x0200));
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10 TOGGLE BIT and p.20 note 1: each read that toggles /OE or
 * /CE toggles I/O6 during the write. A read that holds /OE and /CE low sees
 * no new value. After the write, valid data. */
void test_at28c256_toggle_bit(void) {
    Bench b(at28c256());
    b.byte(0x0300, 0x00);
    b.d.wait(b.s.t_blc_us + 10);
    const uint8_t r1 = b.read(0x5555) & 0x40;
    const uint8_t r2 = b.read(0x5555) & 0x40;
    TEST_ASSERT_NOT_EQUAL(r1, r2);
    b.d.ce(true);
    b.d.oe(true);
    const uint8_t h1 = b.d.read() & 0x40;
    const uint8_t h2 = b.d.read() & 0x40;
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(h1, h2, "no /OE or /CE edge: no toggle");
    b.d.oe(false);
    b.d.ce(false);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(b.read(0x5555), b.read(0x5555));
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.16 6.11: AA/55/A0, then 1 to 64 data bytes (note 4). The data
 * is written. SDP is on at the end of the write. The command data is not
 * written (p.10). */
void test_at28c256_sdp_enable_with_data(void) {
    Bench b(at28c256());
    b.sdp_enable_code();
    b.byte(0x0100, 0x10);
    b.byte(0x0101, 0x11);
    b.wait_cycle();
    TEST_ASSERT_TRUE(b.c.sdp_enabled);
    TEST_ASSERT_EQUAL_HEX8(0x10, b.c.mem[0x0100]);
    TEST_ASSERT_EQUAL_HEX8(0x11, b.c.mem[0x0101]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x5555]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x2AAA]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.16 note 2: "activated at end of write even if no other data
 * is loaded". */
void test_at28c256_sdp_enable_without_data(void) {
    Bench b(at28c256());
    b.sdp_enable_code();
    b.wait_cycle();
    TEST_ASSERT_TRUE(b.c.sdp_enabled);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x5555]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.11: with SDP on, a write without the 3-byte code starts the
 * write timers and writes no data. For t_WC a read is a polling read. */
void test_at28c256_protected_write_stores_nothing(void) {
    Bench b(at28c256());
    b.c.sdp_enabled = true;
    b.byte(0x0100, 0x55);
    b.d.wait(b.s.t_blc_us + 10);
    TEST_ASSERT_FALSE(b.c.idle(b.d.t));
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x0100) & 0x80); /* ~55h on I/O7 */
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0100]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10 and p.18 6.13: with SDP on, the 3-byte code before the
 * data writes the data. SDP stays on. */
void test_at28c256_protected_write_with_the_prefix(void) {
    Bench b(at28c256());
    b.c.sdp_enabled = true;
    b.sdp_enable_code();
    for (uint32_t i = 0; i < 64; i++) {
        b.byte(0x7FC0 + i, (uint8_t)i);
    }
    b.wait_cycle();
    TEST_ASSERT_TRUE(b.c.sdp_enabled);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x7FC0]);
    TEST_ASSERT_EQUAL_HEX8(0x3F, b.c.mem[0x7FFF]);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.17 6.12: the disable code, then 1 to 64 data bytes (note 4).
 * The data is written and SDP is off at the end of the write. */
void test_at28c256_sdp_disable_with_data(void) {
    Bench b(at28c256());
    b.c.sdp_enabled = true;
    b.sdp_disable_code();
    for (uint32_t i = 0; i < 64; i++) {
        b.byte(i, (uint8_t)(0x40 + i));
    }
    b.wait_cycle();
    TEST_ASSERT_FALSE(b.c.sdp_enabled);
    for (uint32_t i = 0; i < 64; i++) {
        TEST_ASSERT_EQUAL_HEX8((uint8_t)(0x40 + i), b.c.mem[i]);
    }
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x5555]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.17 note 2: off "at end of write period even if no other data
 * is loaded". */
void test_at28c256_sdp_disable_without_data(void) {
    Bench b(at28c256());
    b.c.sdp_enabled = true;
    b.sdp_disable_code();
    b.wait_cycle();
    TEST_ASSERT_FALSE(b.c.sdp_enabled);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x5555]);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.10: "the memory addresses used in the sequence may be
 * written with data in either a byte or page write operation". With SDP off,
 * AA at 5555H alone is a byte write. With SDP on, it writes nothing (p.11). */
void test_at28c256_unfinished_prefix_is_a_write(void) {
    Bench b(at28c256());
    b.byte(0x5555, 0xAA);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0xAA, b.c.mem[0x5555]);
    ASSERT_CLEAN(b.c);
    Bench p(at28c256());
    p.c.sdp_enabled = true;
    p.byte(0x5555, 0xAA);
    p.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0xFF, p.c.mem[0x5555]);
    ASSERT_CLEAN(p.c);
}

/* AT28C_Software_Chip_Erase.pdf p.1: AA/55/80/AA/55/10 sets each byte to FFh
 * in t_EC (20 ms max). "The software data protection is still enabled even
 * after the software chip erase is performed." */
void test_at28c256_software_chip_erase(void) {
    Bench b(at28c256());
    memset(b.c.mem.data(), 0x00, b.c.mem.size());
    b.c.sdp_enabled = true;
    b.erase_code();
    TEST_ASSERT_FALSE(b.c.idle(b.d.t));
    b.d.wait(b.s.t_ec_us);
    TEST_ASSERT_TRUE(b.c.idle(b.d.t));
    TEST_ASSERT_EQUAL_UINT32(1, b.c.chip_erases);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x7FFF]);
    TEST_ASSERT_TRUE(b.c.sdp_enabled);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.11 DEVICE IDENTIFICATION: with A9 at 12 V +- 0.5 V, the 64
 * bytes at 7FC0H-7FFFH are an extra array, written and read as the main
 * array. */
void test_at28c256_identification_bytes(void) {
    Bench b(at28c256());
    b.d.a9(HIGH_VOLTAGE);
    b.byte(0x7FC0, 0x42);
    b.byte(0x7FFF, 0x43);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x42, b.read(0x7FC0));
    TEST_ASSERT_EQUAL_HEX8(0x43, b.read(0x7FFF));
    b.d.a9(LOGIC_LOW);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0x7FC0));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x7FC0]);
    TEST_ASSERT_EQUAL_HEX8(0x42, b.c.id_mem[0]);
    ASSERT_CLEAN(b.c);
}

/* AT28C256.pdf p.11 Table 6-1 "Chip Erase" and p.15 6.10: /CE low, /OE at VH,
 * tS 5 us, /WE low for tW 10 ms, tH 5 us. */
void test_at28c256_chip_erase_with_oe_at_vh(void) {
    Bench b(at28c256());
    memset(b.c.mem.data(), 0x00, b.c.mem.size());
    b.hv_erase(HIGH_VOLTAGE, 5, 10000, 5);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.hv_erases);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x7FFF]);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(0, b.c.write_cycles, "the erase pulse is not a byte write");
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------------- AT28C64B */

/* AT28C64B.pdf p.3 4.1-4.2: read and byte write. */
void test_at28c64b_read_and_byte_write(void) {
    Bench b(at28c64b());
    b.we_byte(0x1FFF, 0x5A);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.read(0x1FFF));
    ASSERT_CLEAN(b.c);
}

/* AT28C64B.pdf p.3 4.3: 1 to 64 bytes with the same A6-A12, one cycle. p.4
 * 4.4: DATA polling. */
void test_at28c64b_page_write(void) {
    Bench b(at28c64b());
    for (uint32_t i = 0; i < 64; i++) {
        b.byte(0x1FC0 + i, (uint8_t)i);
    }
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x1FFF) & 0x80); /* ~3Fh on I/O7 */
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x3F, b.read(0x1FFF));
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* AT28C64B.pdf p.10: the SDP codes at 1555H/0AAAH (A12-A0). The part decodes
 * only A12-A0, so 5555H/2AAAH are the same addresses. */
void test_at28c64b_sdp_on_13_address_bits(void) {
    Bench b(at28c64b());
    b.c.sdp_enabled = true;
    b.byte(0x1555, 0xAA);
    b.byte(0x0AAA, 0x55);
    b.byte(0x1555, 0x80);
    b.byte(0x1555, 0xAA);
    b.byte(0x0AAA, 0x55);
    b.byte(0x1555, 0x20);
    b.byte(0x0000, 0x77);
    b.wait_cycle();
    TEST_ASSERT_FALSE(b.c.sdp_enabled);
    TEST_ASSERT_EQUAL_HEX8(0x77, b.c.mem[0x0000]);
    b.sdp_enable_code();
    b.wait_cycle();
    TEST_ASSERT_TRUE(b.c.sdp_enabled);
    ASSERT_CLEAN(b.c);
}

/* AT28C64B.pdf p.4 4.7: A9 at 12 V +- 0.5 V, 1FC0H-1FFFH. */
void test_at28c64b_identification_bytes(void) {
    Bench b(at28c64b());
    b.d.a9(HIGH_VOLTAGE);
    b.byte(0x1FC5, 0x99);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x99, b.read(0x1FC5));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1FC5]);
    ASSERT_CLEAN(b.c);
}

/* AT28C64B.pdf p.5 6 "Chip Erase" and p.9 18: tS = tH = 1 us, tW 10 ms. */
void test_at28c64b_chip_erase_with_oe_at_vh(void) {
    Bench b(at28c64b());
    memset(b.c.mem.data(), 0x00, b.c.mem.size());
    b.hv_erase(HIGH_VOLTAGE, 1, 10000, 1);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.hv_erases);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1234]);
    ASSERT_CLEAN(b.c);
}

/* The AT28C64B datasheet gives no software chip erase: the 6-byte erase code
 * erases nothing. */
void test_at28c64b_has_no_software_chip_erase(void) {
    Bench b(at28c64b());
    memset(b.c.mem.data(), 0x00, b.c.mem.size());
    b.erase_code();
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(0, b.c.chip_erases);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x0100]);
}

/* ------------------------------------------------------------ CAT28C64B */

/* --------------------------------------------------------------- X2864A */

/* X2864A.pdf p.7 WRITES: CE- or WE-controlled; DATA polling on I/O7. */
void test_x2864a_byte_write(void) {
    Bench b(x2864a());
    b.we_byte(0x1000, 0x7F);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x1000) & 0x80);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x7F, b.read(0x1000));
    ASSERT_CLEAN(b.c);
}

/* X2864A.pdf p.6-7: up to 16 bytes with the same A4-A12, each within 3-20 us
 * of the previous /WE fall, the load within tPLW 150 us. */
void test_x2864a_page_write(void) {
    Bench b(x2864a());
    for (uint32_t i = 0; i < 16; i++) {
        b.byte(0x0030 + i, (uint8_t)(0xA0 + i));
        b.d.wait(3); /* /CE falls 5 us apart */
    }
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    TEST_ASSERT_EQUAL_HEX8(0xAF, b.c.mem[0x003F]);
    ASSERT_CLEAN(b.c);
}

/* X2864A.pdf p.7: "Each successive byte write cycle must begin within 20 us of
 * the falling edge of WE of the preceding cycle." A byte 21 us after the
 * previous fall (6 us after its rise) comes after the load ended. */
void test_x2864a_t_blc_from_the_fall(void) {
    Bench b(x2864a());
    b.we_byte(0x0000, 0x01, 15);
    b.d.wait(5); /* 21 us after the fall */
    b.we_byte(0x0001, 0x02);
    ASSERT_ONLY_RULE(b.c, "t_wc_write", "X2864A.pdf p.6-7");
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x01, b.c.mem[0x0000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0001]);
}

/* X2864A.pdf p.7 DATA POLLING: I/O7 only. The part has no toggle bit, so the
 * model does not toggle I/O6. */
void test_x2864a_has_no_toggle_bit(void) {
    Bench b(x2864a());
    b.byte(0x0000, 0x00);
    TEST_ASSERT_EQUAL_HEX8(b.read(0x0000), b.read(0x0000));
    ASSERT_CLEAN(b.c);
}

/* X2864A.pdf p.7: write protection is noise protection, VCC sense and write
 * inhibit. The part has no command decoder: AA at 1555H is data. */
void test_x2864a_has_no_command_decoder(void) {
    Bench b(x2864a());
    b.byte(0x1555, 0xAA);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0xAA, b.c.mem[0x1555]);
    ASSERT_CLEAN(b.c);
}

/* X2864A.pdf p.2: any pin 7 V max. */
void test_x2864a_allows_no_high_voltage(void) {
    Eeprom28 c(x2864a());
    TEST_ASSERT_EQUAL_HEX8(0, c.high_voltage_pins());
}

/* ------------------------------------------------------- negative tests */

void test_at28c256_write_during_the_write_cycle(void) {
    Bench b(at28c256());
    b.byte(0x0000, 0x01);
    b.d.wait(b.s.t_blc_us + 100);
    b.byte(0x0001, 0x02);
    ASSERT_ONLY_RULE(b.c, "t_wc_write", "AT28C256.pdf p.10");
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.c.mem[0x0001], "the part does not take it");
}

/* AT28C_Software_Chip_Erase.pdf p.1 note 2: no byte load until the erase
 * cycle ends. */
void test_at28c256_write_during_the_erase_cycle(void) {
    Bench b(at28c256());
    b.erase_code();
    b.d.wait(1000);
    b.byte(0x0000, 0x01);
    ASSERT_ONLY_RULE(b.c, "t_wc_write", "AT28C_Software_Chip_Erase.pdf p.1");
}

void test_x2864a_bytes_closer_than_t_blc_min(void) {
    Bench b(x2864a());
    b.byte(0x0000, 0x01);
    b.byte(0x0001, 0x02); /* /CE falls 2 us apart */
    ASSERT_ONLY_RULE(b.c, "t_blc_min", "X2864A.pdf p.6");
}

void test_x2864a_page_load_longer_than_t_plw(void) {
    Bench b(x2864a());
    for (uint32_t i = 0; i < 16; i++) {
        b.byte(i, (uint8_t)i);
        b.d.wait(10); /* /CE falls 12 us apart: 180 us in all */
    }
    ASSERT_ONLY_RULE(b.c, "t_plw", "X2864A.pdf p.6");
}

void test_at28c256_byte_in_another_page(void) {
    Bench b(at28c256());
    b.byte(0x003F, 0x01);
    b.byte(0x0040, 0x02);
    ASSERT_ONLY_RULE(b.c, "page_leave", "AT28C256.pdf p.10");
}

void test_at28c256_identification_address_outside_the_bytes(void) {
    Bench b(at28c256());
    b.d.a9(HIGH_VOLTAGE);
    b.read(0x0200);
    ASSERT_ONLY_RULE(b.c, "id_address", "AT28C256.pdf p.11");
}

void test_at28c256_chip_erase_with_a_short_ts(void) {
    Bench b(at28c256());
    b.hv_erase(HIGH_VOLTAGE, 4, 10000, 5);
    ASSERT_ONLY_RULE(b.c, "erase_ts", "AT28C256.pdf p.15");
}

void test_at28c256_chip_erase_with_a_short_tw(void) {
    Bench b(at28c256());
    memset(b.c.mem.data(), 0x00, b.c.mem.size());
    b.hv_erase(HIGH_VOLTAGE, 5, 9999, 5);
    ASSERT_ONLY_RULE(b.c, "erase_tw", "AT28C256.pdf p.15");
    TEST_ASSERT_EQUAL_UINT32(0, b.c.hv_erases);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x0000]);
}

void test_at28c256_chip_erase_with_a_short_th(void) {
    Bench b(at28c256());
    b.hv_erase(HIGH_VOLTAGE, 5, 10000, 4);
    ASSERT_ONLY_RULE(b.c, "erase_th", "AT28C256.pdf p.15");
}

/* /OE leaves VH while /WE is still low. */
void test_at28c256_chip_erase_ended_by_oe(void) {
    Bench b(at28c256());
    b.d.ce(true);
    b.d.oe_hv(HIGH_VOLTAGE);
    b.d.wait(5);
    b.d.we(true);
    b.d.wait(10000);
    b.d.oe_hv(LOGIC_LOW);
    b.d.we(false);
    b.d.ce(false);
    ASSERT_ONLY_RULE(b.c, "erase_th", "AT28C256.pdf p.15");
}

/* ------------------------------------------------------------ CAT28C256 */

/* -------------------------------------------------------------- X28C256 */

/* ------------------------------------------------- AT28C010, AT28C040 */

/* Memory_Datasheets/31/AT28C010.pdf p.3: 1 to 128 bytes with the same A7-A16,
 * t_BLC 150 us, t_WC 10 ms (p.7). */
void test_at28c010_page_write(void) {
    Bench b(at28c010());
    for (uint32_t i = 0; i < 128; i++) {
        b.byte(0x1FF00 + i, (uint8_t)i);
    }
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    TEST_ASSERT_EQUAL_HEX8(0x7F, b.c.mem[0x1FF7F]);
    ASSERT_CLEAN(b.c);
}

/* p.4: A9 at 12 V +- 0.5 V, the 128 bytes at 1FF80H-1FFFFH. */
void test_at28c010_identification_bytes(void) {
    Bench b(at28c010());
    b.d.a9(HIGH_VOLTAGE);
    b.byte(0x1FF80, 0x42);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x42, b.read(0x1FF80));
    TEST_ASSERT_EQUAL_HEX8(0x42, b.c.id_mem[0]);
    ASSERT_CLEAN(b.c);
}

/* p.7 Chip Erase Waveforms: tS 5 us, tW = tH = 10 ms. */
void test_at28c010_chip_erase_with_oe_at_vh(void) {
    Bench b(at28c010());
    memset(b.c.mem.data(), 0x00, b.c.mem.size());
    b.hv_erase(HIGH_VOLTAGE, 5, 10000, 10000);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.hv_erases);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1FFFF]);
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------- 28C16A, AT28C16, X2816A */

/* ------------------------------------------------------ AT28C04, XL2804A */

/* Memory_Datasheets/32/AT28C16.pdf p.3, p.6: a byte write with a /WE pulse of
 * 1 us (tWP 100-1000 ns). */
void test_at28c16_byte_write(void) {
    Bench b(at28c16());
    b.we_byte(0x0123, 0x5A);
    b.d.wait(b.s.t_wc_us);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.read(0x0123));
    ASSERT_CLEAN(b.c);
}

/* Memory_Datasheets/32/AT28C16.pdf p.6: tWC runs from the fall of /WE. */
void test_at28c16_cycle_counts_from_the_fall(void) {
    Bench b(at28c16());
    const uint64_t fall = b.d.t;
    b.we_byte(0x0123, 0x5A);
    TEST_ASSERT_FALSE(b.c.idle(fall + b.s.t_wc_us - 1));
    TEST_ASSERT_TRUE(b.c.idle(fall + b.s.t_wc_us));
}

/* --------------------------------------------------- AT28C17, AT28C64 */

/* -------------------------------------------- negative tests (PR O) */

/* tWP max 1000 ns: a /WE pulse of 2 us. */
void test_at28c16_write_pulse_longer_than_t_wp_max(void) {
    Bench b(at28c16());
    b.we_byte(0x0000, 0x01, 2);
    ASSERT_ONLY_RULE(b.c, "t_wp_max", "Memory_Datasheets/32/AT28C16.pdf p.6");
}

/* tDV: the byte on D0-D7 changes 2 us after /CE and /WE fell. */
static void data_late(const Eeprom28Spec& spec, const char* page) {
    Bench b(spec);
    b.d.address(0x0010);
    b.d.data(0x00);
    b.d.we(true);
    b.d.ce(true);
    b.d.wait(2);
    b.d.data(0x5A);
    b.d.ce(false);
    b.d.we(false);
    TEST_ASSERT_TRUE_MESSAGE(b.c.has("t_dv"), all_text(b.c).c_str());
    TEST_ASSERT_TRUE_MESSAGE(b.c.text_of("t_dv").find(page) != std::string::npos, b.c.text_of("t_dv").c_str());
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(1, (uint32_t)b.c.violations.size(), all_text(b.c).c_str());
}

void test_x2864a_data_valid_too_late(void) {
    data_late(x2864a(), "X2864A.pdf p.4");
}

/* AT28C010 tH is 10 ms. */
void test_at28c010_chip_erase_with_a_short_th(void) {
    Bench b(at28c010());
    b.hv_erase(HIGH_VOLTAGE, 5, 10000, 9999);
    ASSERT_ONLY_RULE(b.c, "erase_th", "Memory_Datasheets/31/AT28C010.pdf p.7");
}

/* ---------------------------------------------------------- truth tables */

namespace {

const uint8_t kTruthData = 0x00;          /* the byte of a write row */
const uint64_t kTruthSettle = 1000000000; /* a time after every load and cycle */

/* The rows of the table with (erase true) or without the ERASE rows. */
TruthTable truth_rows(const TruthTable& t, bool erase) {
    TruthTable out{t.cite, {}};
    for (const TruthRow& r : t.rows) {
        if ((r.mode == Mode::ERASE) == erase) {
            out.rows.push_back(r);
        }
    }
    return out;
}

/* Drives the truth table of the part (eeprom28c_parts.h) through the model.
 * The identification bytes hold 40h + their index, so an ID read is not
 * the main array. The address is the first identification byte (an ID row
 * needs it), else 1554h.
 *
 * did: the load ends and the cycle runs (Eeprom28::idle), then the byte of
 * the row must be in the main array or the identification bytes at one of
 * the addresses of the row (A0 and A9 from the row). An internal cycle that
 * stores nothing fails the test. A chip erase with /OE at VH counts in
 * hv_erases.
 *
 * Timing: the setup and hold minimums of these parts are in ns, below the
 * 1 us clock. The write rows run with 1 us steps and a 1 us pulse (tWP min
 * is 100 ns or less). A part with tWP max 1000 ns (AT28C16, AT28C17,
 * AT28C64, p.6) runs them with 0 us steps: /WE is low for the 1 us read
 * only. The ERASE rows run with the chip erase times of the part: steps of
 * max(tS, tH) and a pulse of tW. */
void check_28c_truth(const Eeprom28Spec& spec) {
    const Eeprom28Spec* s = &spec;
    TruthAdapter a;
    a.make = [s] {
        Eeprom28* c = new Eeprom28(*s);
        for (size_t i = 0; i < c->id_mem.size(); i++) {
            c->id_mem[i] = (uint8_t)(0x40 + i);
        }
        return std::unique_ptr<Chip>(c);
    };
    a.address = s->id_base ? s->id_base : 0x1554u % s->size;
    a.data = kTruthData;
    a.seed = [s](Chip& c, uint32_t at, uint8_t v) { static_cast<Eeprom28&>(c).mem[at % s->size] = v; };
    a.cell = [s](Chip& c, uint32_t at) { return static_cast<Eeprom28&>(c).mem[at % s->size]; };
    const uint32_t base = a.address;
    a.did = [s, base](Chip& c) {
        Eeprom28& e = static_cast<Eeprom28&>(c);
        e.idle(kTruthSettle);
        bool stored = false;
        for (uint32_t bits : {0x000u, 0x001u, 0x200u, 0x201u}) {
            const uint32_t at = ((base & ~0x201u) | bits) % s->size;
            stored = stored || e.mem[at] == kTruthData;
            if (s->id_base && at >= s->id_base && at - s->id_base < e.id_mem.size()) {
                stored = stored || e.id_mem[at - s->id_base] == kTruthData;
            }
        }
        TEST_ASSERT_FALSE_MESSAGE(e.write_cycles > 0 && !stored, "an internal cycle ran and stored nothing");
        /* An ERASE row seeds 00h: only a cycle counts as a stored byte. */
        return (e.write_cycles > 0 && stored) || e.hv_erases > 0;
    };
    if (s->id_base) {
        a.id = [s](uint32_t at) { return (uint8_t)(0x40 + (at % s->size) - s->id_base); };
    }
    a.step_us = s->t_wp_max_ns ? 0 : 1;
    a.pulse_us = s->t_wp_max_ns ? 0 : 1;
    check_truth_table(truth_rows(s->truth, false), a);

    const TruthTable erase = truth_rows(s->truth, true);
    if (!erase.rows.empty()) {
        a.step_us = s->hv_erase_ts_us > s->hv_erase_th_us ? s->hv_erase_ts_us : s->hv_erase_th_us;
        a.pulse_us = s->hv_erase_tw_us;
        a.erase_oe_low_us = s->hv_erase_oe_low_us;
        check_truth_table(erase, a);
    }
}

}  // namespace

/* AT28C256.pdf p.11 Table 6-1 Operating Modes: every row. */
void test_at28c256_truth_table(void) {
    check_28c_truth(at28c256());
}

/* AT28C64B.pdf p.5 6. Operating Modes: every row. */
void test_at28c64b_truth_table(void) {
    check_28c_truth(at28c64b());
}

/* X2864A.pdf p.2 Mode Selection: every row. */
void test_x2864a_truth_table(void) {
    check_28c_truth(x2864a());
}

/* Memory_Datasheets/31/AT28C010.pdf p.4 Operating Modes: every row. */
void test_at28c010_truth_table(void) {
    check_28c_truth(at28c010());
}

/* Memory_Datasheets/32/AT28C16.pdf p.4 Operating Modes: every row. */
void test_at28c16_truth_table(void) {
    check_28c_truth(at28c16());
}

/* ------------------------------------------- WE128K8, WE256K8, WE512K8 */

/* Memory_Datasheets/44/WE256K8.pdf p.10 Fig. 10 and p.11 Fig. 11: the command bytes at
 * 5555/2AAA (A14-A0) of the block at `base`. */
static void we_enable_code(Bench& b, uint32_t base) {
    b.byte(base + 0x5555, 0xAA);
    b.byte(base + 0x2AAA, 0x55);
    b.byte(base + 0x5555, 0xA0);
}

static void we_disable_code(Bench& b, uint32_t base) {
    b.byte(base + 0x5555, 0xAA);
    b.byte(base + 0x2AAA, 0x55);
    b.byte(base + 0x5555, 0x80);
    b.byte(base + 0x5555, 0xAA);
    b.byte(base + 0x2AAA, 0x55);
    b.byte(base + 0x5555, 0x20);
}

/* ------------------------------------------- 28C64A, AT28HC64B, X28HC64 */

/* ------------------------------------------------------- X2816B, X2816C */

/* Memory_Datasheets/48/X2816B.pdf and Memory_Datasheets/48/X2816C.pdf p.7 Page Write Operation: up to 16 bytes with the
 * same A4-A10, each within 3-20 us of the fall of the preceding /WE (p.4
 * tBLC). DATA polling on I/O7 (p.7). */
static void xicor2816_page_write(const Eeprom28Spec& spec) {
    Bench b(spec);
    for (uint32_t i = 0; i < 16; i++) {
        b.byte(0x0230 + i, (uint8_t)(0x20 + i));
        b.d.wait(3); /* /CE falls 5 us apart */
    }
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x023F) & 0x80);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    TEST_ASSERT_EQUAL_HEX8(0x2F, b.read(0x023F));
    ASSERT_CLEAN(b.c);
}

/* p.7: "the page write window is infinitely wide" while each byte comes within
 * 20 us of the preceding /WE fall. 16 bytes 12 us apart (180 us) is one page
 * load: the parts have no tPLW. */
static void xicor2816_long_page_load(const Eeprom28Spec& spec) {
    Bench b(spec);
    for (uint32_t i = 0; i < 16; i++) {
        b.byte(i, (uint8_t)i);
        b.d.wait(10);
    }
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    TEST_ASSERT_EQUAL_HEX8(0x0F, b.c.mem[0x000F]);
    ASSERT_CLEAN(b.c);
}

/* p.7: a byte 21 us after the preceding /WE fall comes after the load ended. */
static void xicor2816_byte_after_t_blc(Bench& b) {
    b.we_byte(0x0000, 0x01, 15);
    b.d.wait(5); /* 21 us after the fall */
    b.we_byte(0x0001, 0x02);
}

static void xicor2816_only_the_first_byte_stored(Bench& b) {
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x01, b.c.mem[0x0000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0001]);
}

/* p.7 DATA Polling: I/O7 only, no toggle bit. */
static void xicor2816_no_toggle_bit(const Eeprom28Spec& spec) {
    Bench b(spec);
    b.byte(0x0000, 0x00);
    TEST_ASSERT_EQUAL_HEX8(b.read(0x0000), b.read(0x0000));
    ASSERT_CLEAN(b.c);
}

/* p.7 Write Protection: noise protection, VCC sense and write inhibit. The
 * parts have no command decoder: AA at 555H is data. */
static void xicor2816_no_command_decoder(const Eeprom28Spec& spec) {
    Bench b(spec);
    b.byte(0x0555, 0xAA);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0xAA, b.c.mem[0x0555]);
    ASSERT_CLEAN(b.c);
}

/* p.4 tDW: 500 us from the poll that found the end of the cycle. */
static void xicor2816_write_499_us_after_the_poll(Bench& b) {
    b.byte(0x0000, 0x01);
    b.wait_cycle();
    b.read(0x0000);
    b.d.wait(499);
    b.byte(0x0001, 0x02);
}

/* p.2 Typical Power-Up Timing: tPUR 1 ms, tPUW 5 ms. A write before tPUW
 * starts no cycle. */
static void xicor2816_power_up_then_read(Bench& b) {
    b.c.vcc_switched(false, b.d.t);
    b.c.vcc_switched(true, b.d.t);
    b.read(0x0040);
}

static void xicor2816_early_write_stores_nothing(Bench& b) {
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(0, b.c.write_cycles);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x0040]);
}

/* --------------------------------------------- X28C64, X28256, X28C010 */

/* p.7 Page Write Operation: 64 bytes with the same A6 and up, each /WE fall
 * within 100 us of the preceding one. DATA polling and the toggle bit. */
static void xicor_page_write(const Eeprom28Spec& spec, uint32_t base, uint32_t count) {
    Bench b(spec);
    for (uint32_t i = 0; i < count; i++) {
        b.byte(base + i, (uint8_t)(0x80 | i));
    }
    b.d.wait(b.s.t_blc_us + 1);
    const uint32_t last = base + count - 1;
    const uint8_t want = (uint8_t)(0x80 | (count - 1));
    TEST_ASSERT_EQUAL_HEX8((uint8_t)(~want & 0x80), b.read(last) & 0x80);
    TEST_ASSERT_NOT_EQUAL(b.read(last) & 0x40, b.read(last) & 0x40);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    TEST_ASSERT_EQUAL_HEX8(want, b.read(last));
    ASSERT_CLEAN(b.c);
}

/* A byte that leaves the page of the load. */
static void xicor_byte_leaves_the_page(const Eeprom28Spec& spec) {
    Bench b(spec);
    b.byte(0x0000, 0x01);
    b.byte((uint32_t)spec.page_size, 0x02);
    ASSERT_ONLY_RULE(b.c, "page_leave", "Memory_Datasheets/48/X28C010.pdf p.4");
}

/* p.4 tWC: 10 ms max. */
static void xicor_write_cycle_is_10_ms(const Eeprom28Spec& spec) {
    Bench b(spec);
    b.byte(0x0040, 0x80);
    b.d.wait(9990);
    TEST_ASSERT_FALSE_MESSAGE(b.c.idle(b.d.t), "the cycle is still running at 9990 us after the last byte");
    b.d.wait(10);
    TEST_ASSERT_TRUE_MESSAGE(b.c.idle(b.d.t), "the cycle is over at tWC = 10 ms");
    TEST_ASSERT_EQUAL_HEX8(0x80, b.c.mem[0x0040]);
    ASSERT_CLEAN(b.c);
}

/* p.7: with SDP on, an illegal write: "DATA Polling will not operate". The
 * part is idle and stores nothing. */
static void xicor_protected_write_gives_no_cycle(const Eeprom28Spec& spec) {
    Bench b(spec);
    b.c.sdp_enabled = true;
    b.byte(0x0100, 0x55);
    b.d.wait(b.s.t_blc_us + 1);
    TEST_ASSERT_TRUE(b.c.idle(b.d.t));
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.read(0x0100), "no complement on I/O7");
    TEST_ASSERT_EQUAL_UINT32(0, b.c.write_cycles);
    b.sdp_enable_code();
    b.byte(0x0100, 0x55);
    b.wait_cycle();
    TEST_ASSERT_EQUAL_HEX8(0x55, b.c.mem[0x0100]);
    TEST_ASSERT_TRUE(b.c.sdp_enabled);
    ASSERT_CLEAN(b.c);
}

/* tDW 10 us: a write 9 us after the read that found the end of the cycle. */
static void xicor_write_9_us_after_the_poll(Bench& b) {
    b.byte(0x0000, 0x01);
    b.wait_cycle();
    b.read(0x0000);
    b.d.wait(9);
    b.byte(0x0001, 0x02);
}

/* ------------------------------------------- 1990 Atmel Data Book parts */

/* Memory_Datasheets/48/AT28HC64.pdf, Memory_Datasheets/48/AT28PC64.pdf p.2: 1 to 32 bytes with the
 * same A5-A12, each byte within 150 us of the first byte; p.6 tWC 2 ms max. */
static void atmel_page32_write(const Eeprom28Spec& spec) {
    Bench b(spec);
    for (uint32_t i = 0; i < 32; i++) {
        b.byte(0x0040 + i, (uint8_t)(0x80 | i));
    }
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x005F) & 0x80); /* ~9Fh on I/O7 */
    b.wait_cycle();
    for (uint32_t i = 0; i < 32; i++) {
        TEST_ASSERT_EQUAL_HEX8((uint8_t)(0x80 | i), b.c.mem[0x0040 + i]);
    }
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* p.6: the write cycle is 2 ms from the last byte. */
static void atmel_page32_cycle_is_2_ms(const Eeprom28Spec& spec) {
    Bench b(spec);
    b.byte(0x0040, 0x80);
    b.d.wait(1990);
    TEST_ASSERT_FALSE_MESSAGE(b.c.idle(b.d.t), "the cycle is still running at 1990 us after the last byte");
    b.d.wait(10);
    TEST_ASSERT_TRUE_MESSAGE(b.c.idle(b.d.t), "the cycle is over at tWC = 2 ms");
    TEST_ASSERT_EQUAL_HEX8(0x80, b.c.mem[0x0040]);
    ASSERT_CLEAN(b.c);
}

/* -------------------------------------------------------- Catalyst 1992-2004 */

/* Memory_Datasheets/48/CAT28C257.pdf and Memory_Datasheets/48/CAT28C010.pdf p.7: 1 to 128 bytes,
 * one write cycle. */
static void check_cat_page128(const Eeprom28Spec& s, uint32_t base) {
    Bench b(s);
    for (uint32_t i = 0; i < 128; i++) {
        b.byte(base + i, (uint8_t)i);
    }
    b.wait_cycle();
    for (uint32_t i = 0; i < 128; i++) {
        TEST_ASSERT_EQUAL_HEX8((uint8_t)i, b.c.mem[base + i]);
    }
    TEST_ASSERT_EQUAL_UINT32(1, b.c.write_cycles);
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------------- ST M28 */

/* The M28C64 chip erase (p.6, p.7 Figure 7, Table 5): /CE low, /OE at
 * VCC + 7 V, /WE low for tWLWH2 (10 ms), /OE low tGLWH (1 us) before /WE
 * rises. */
static void m28c64_chip_erase(Bench& b, bool oe_low_first) {
    b.d.ce(true);
    b.d.oe_hv(HIGH_VOLTAGE);
    b.d.wait(1);
    b.d.we(true);
    b.d.wait(10000);
    if (oe_low_first) {
        b.d.oe(true);
        b.d.oe_hv(LOGIC_LOW);
        b.d.wait(1);
        b.d.we(false);
        b.d.oe(false);
    } else {
        b.d.we(false);
        b.d.wait(1);
        b.d.oe_hv(LOGIC_LOW);
    }
    b.d.ce(false);
}

/* ------------------------------------------------------------ Samsung KM28C */

/* The NEC sheets give t_BLC 3 us min (fall to fall) and, on the UPD28C256,
 * tWPH 2 us min: a byte, then 2 us more. */
static void nec_byte(Bench& b, uint32_t a, uint8_t v) {
    b.byte(a, v);
    b.d.wait(2);
}

static void upd28c256_erase_code(Bench& b) {
    nec_byte(b, 0x5555, 0xAA);
    nec_byte(b, 0x2AAA, 0x55);
    nec_byte(b, 0x5555, 0x80);
    nec_byte(b, 0x5555, 0xAA);
    nec_byte(b, 0x2AAA, 0x55);
    nec_byte(b, 0x5555, 0x10);
}

void run_eeprom28c_tests(void) {
    RUN_TEST(test_at28c256_read);
    RUN_TEST(test_at28c256_byte_write_we_controlled);
    RUN_TEST(test_at28c256_byte_write_ce_controlled);
    RUN_TEST(test_at28c256_page_write);
    RUN_TEST(test_at28c256_write_inhibit_with_oe_low);
    RUN_TEST(test_at28c256_data_polling);
    RUN_TEST(test_at28c256_toggle_bit);
    RUN_TEST(test_at28c256_sdp_enable_with_data);
    RUN_TEST(test_at28c256_sdp_enable_without_data);
    RUN_TEST(test_at28c256_protected_write_stores_nothing);
    RUN_TEST(test_at28c256_protected_write_with_the_prefix);
    RUN_TEST(test_at28c256_sdp_disable_with_data);
    RUN_TEST(test_at28c256_sdp_disable_without_data);
    RUN_TEST(test_at28c256_unfinished_prefix_is_a_write);
    RUN_TEST(test_at28c256_software_chip_erase);
    RUN_TEST(test_at28c256_identification_bytes);
    RUN_TEST(test_at28c256_chip_erase_with_oe_at_vh);
    RUN_TEST(test_at28c64b_read_and_byte_write);
    RUN_TEST(test_at28c64b_page_write);
    RUN_TEST(test_at28c64b_sdp_on_13_address_bits);
    RUN_TEST(test_at28c64b_identification_bytes);
    RUN_TEST(test_at28c64b_chip_erase_with_oe_at_vh);
    RUN_TEST(test_at28c64b_has_no_software_chip_erase);
    RUN_TEST(test_x2864a_byte_write);
    RUN_TEST(test_x2864a_page_write);
    RUN_TEST(test_x2864a_t_blc_from_the_fall);
    RUN_TEST(test_x2864a_has_no_toggle_bit);
    RUN_TEST(test_x2864a_has_no_command_decoder);
    RUN_TEST(test_x2864a_allows_no_high_voltage);
    RUN_TEST(test_at28c256_write_during_the_write_cycle);
    RUN_TEST(test_at28c256_write_during_the_erase_cycle);
    RUN_TEST(test_x2864a_bytes_closer_than_t_blc_min);
    RUN_TEST(test_x2864a_page_load_longer_than_t_plw);
    RUN_TEST(test_at28c256_byte_in_another_page);
    RUN_TEST(test_at28c256_identification_address_outside_the_bytes);
    RUN_TEST(test_at28c256_chip_erase_with_a_short_ts);
    RUN_TEST(test_at28c256_chip_erase_with_a_short_tw);
    RUN_TEST(test_at28c256_chip_erase_with_a_short_th);
    RUN_TEST(test_at28c256_chip_erase_ended_by_oe);
    RUN_TEST(test_at28c010_page_write);
    RUN_TEST(test_at28c010_identification_bytes);
    RUN_TEST(test_at28c010_chip_erase_with_oe_at_vh);
    RUN_TEST(test_at28c16_byte_write);
    RUN_TEST(test_at28c16_write_pulse_longer_than_t_wp_max);
    RUN_TEST(test_x2864a_data_valid_too_late);
    RUN_TEST(test_at28c010_chip_erase_with_a_short_th);
    RUN_TEST(test_at28c256_truth_table);
    RUN_TEST(test_at28c64b_truth_table);
    RUN_TEST(test_x2864a_truth_table);
    RUN_TEST(test_at28c010_truth_table);
    RUN_TEST(test_at28c16_truth_table);
    RUN_TEST(test_at28c16_cycle_counts_from_the_fall);
}
