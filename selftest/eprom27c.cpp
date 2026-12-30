/*
 * Self-tests of the 27C parts from Memory_Datasheets/ (folders 18, 20, 21,
 * 23, 24, 26 and 47): the EPROM model (chips/eprom27.h) with the
 * specs of eprom27_parts.h.
 *
 * A reference test does the function as the datasheet shows it: no
 * violation, and the documented result. A negative test breaks one rule: the
 * rule fires with its page. The driver below takes every level and time from
 * the spec, so one driver serves every pulse kind.
 */

#include <unity.h>

#include <algorithm>

#include "bench27.h"
#include "pinout27.h"
#include "truth27.h"

using namespace ds;
using namespace ds::b27;

/* ---- The part list ----------------------------------------------------- */

/*  */
#define EPROM27C_PARTS(X) \
    X(am27c256, am27c256(), "Memory_Datasheets/18/AM27C256.pdf p.5") \
    X(am27c040, am27c040(), "Memory_Datasheets/47/AM27C040.pdf p.5") \
    X(m27c801, m27c801(), "Memory_Datasheets/23/M27C801.pdf p.9") \
    X(w27c020, w27c020(), "Memory_Datasheets/47/W27C020.pdf p.10")

#define EPROM27C_TESTS(name, spec, flow)                                         \
    void test_##name##_algorithm(void) { part_algorithm(spec); }                 \
    void test_##name##_read(void) { part_read(spec); }                           \
    void test_##name##_program_inhibit(void) { part_program_inhibit(spec); }     \
    void test_##name##_no_final_check(void) { part_no_final_check(spec, flow); } \
    void test_##name##_two_pulses_without_a_verify(void) { part_two_pulses_without_a_verify(spec, flow); }
EPROM27C_PARTS(EPROM27C_TESTS)

/* ---- The identifier of each part with codes --------------------------- */

void test_am27c256_identifier(void) {
    Bench b(am27c256());
    identifier(b);
    ASSERT_CLEAN(b.c);
}

void test_am27c040_identifier(void) {
    Bench b(am27c040());
    identifier(b);
    ASSERT_CLEAN(b.c);
}

void test_m27c801_identifier(void) {
    Bench b(m27c801());
    identifier(b);
    ASSERT_CLEAN(b.c);
}

void test_w27c020_identifier(void) {
    Bench b(w27c020());
    identifier(b);
    ASSERT_CLEAN(b.c);
}

/* ---- The pulse limits of the parts that give one ---------------------- */

void test_m27c801_pulse_limit(void) { part_pulse_limit(m27c801(), "Memory_Datasheets/23/M27C801.pdf p.9"); }
void test_w27c020_pulse_limit(void) { part_pulse_limit(w27c020(), "Memory_Datasheets/47/W27C020.pdf p.10"); }

/* AMD Flashrite gives no pulse limit (Memory_Datasheets/18/AM27C256.pdf p.5): 30 pulses with a
 * verify after each break no rule. */
void test_am27c256_no_pulse_limit_in_the_datasheet(void) {
    Bench b(am27c256());
    b.d.vpp(HIGH_VOLTAGE);
    b.d.wait(2);
    b.c.pulses_needed[0x100] = 30;
    for (int i = 0; i < 30; i++) {
        pulse(b, 0x100, 0x00, 100);
        verify(b);
    }
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x100]);
    TEST_ASSERT_TRUE_MESSAGE(b.c.violations_text().empty(), all_text(b.c).c_str());
}

/* ---- The 27256 kind: /CE pulse with /OE at VIH, verify with /CE at VIH -- */

/* Memory_Datasheets/18/AM27C256.pdf p.6: /CE and /OE low with VPP on is a read (VPP X), not a
 * pulse. Nothing programs. */
void test_am27c256_read_with_vpp_on_programs_nothing(void) {
    Bench b(am27c256());
    b.d.vpp(HIGH_VOLTAGE);
    b.d.wait(2);
    b.d.address(0x40);
    TEST_ASSERT_EQUAL_HEX8(0xFF, read_at(b, 0x40));
    ASSERT_CLEAN(b.c);
    TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)b.c.pulses.size());
}

/* ---- The overlap pulse of the AMD and Macronix /PGM parts -------------- */

/* ---- M27C801 MARGIN MODE (p.9 Figure 8) -------------------------------- */

void test_m27c801_program_without_margin_mode(void) {
    Bench b(m27c801());
    b.d.wait(2);
    pulse(b, 0x100, 0x00, 50);
    ASSERT_ONLY_RULE(b.c, "margin", "Memory_Datasheets/23/M27C801.pdf p.9");
}

void test_m27c801_margin_mode_not_reset(void) {
    Bench b(m27c801());
    margin(b, true);
    b.c.finish(b.d.t);
    ASSERT_ONLY_RULE(b.c, "margin_reset", "Memory_Datasheets/23/M27C801.pdf p.9");
}

/* ---- The NMOS 2764 kind: two methods ---------------------------------- */

/* Memory_Datasheets/18/AM27C256.pdf p.6 MODE SELECT TABLE: every row. p.5: 100 us pulses. */
void test_am27c256_truth_table(void) {
    t27::Widths w;
    w.program_us = 100;
    t27::check(am27c256(), w);
}

/* Memory_Datasheets/47/AM27C040.pdf p.6 MODE SELECT TABLE: every row. p.5: 100 us pulses. */
void test_am27c040_truth_table(void) {
    t27::Widths w;
    w.program_us = 100;
    t27::check(am27c040(), w);
}

/* Memory_Datasheets/23/M27C801.pdf p.3 Table 3, Table 4: every row. p.8 Table 11: tELEH 50 us. */
void test_m27c801_truth_table(void) {
    t27::Widths w;
    w.program_us = 50;
    t27::check(m27c801(), w);
}

/* Memory_Datasheets/47/W27C020.pdf p.2 Erase Mode and Erase Verify Mode, p.11 Smart Erase: VPP
 * and A9 at VPE, /CE low, /OE high, A0 and the other address pins low, data
 * pins high, one /PGM low pulse of 100 ms; then the erase verify of every
 * byte with VPP at VPE, /CE and /OE low, /PGM high. */
bool w020_erase(Bench& b, Level verify_vpp) {
    PinDriver& d = b.d;
    d.ce(false);
    d.oe(false);
    d.pgm(false);
    d.address(0);
    d.data(0xFF);
    d.wait(2);
    d.vpp(HIGH_VOLTAGE);
    d.wait(2); /* TVPS */
    d.ce(true);
    d.a9(HIGH_VOLTAGE);
    d.wait(2); /* TCES, TOES */
    d.pgm(true);
    d.wait(100000); /* TPWE */
    d.pgm(false);
    d.wait(2); /* TAHE */
    d.a9(LOGIC_LOW);
    d.vpp(verify_vpp);
    d.release();
    d.wait(2);
    d.oe(true);
    bool pass = true;
    for (uint32_t a = 0; a < b.s.size; a++) {
        d.address(a);
        d.wait(1);
        if (d.read() != 0xFF) {
            pass = false;
            break;
        }
    }
    d.ce(false);
    d.oe(false);
    d.vpp(LOGIC_HIGH);
    d.wait(2);
    return pass;
}

/* An erase row with the address and data pins at X (erase_pins_any) gets its
 * own key for tCES. The RURP shield reports tCES as a limit, and this key must
 * stay a failure. Here /PGM is low before /CE falls. */
void test_pins_any_erase_begins_on_ce(void) {
    EpromSpec s = w27c020();
    s.erase_pins_any = true;
    Bench b(s);
    PinDriver& d = b.d;
    d.ce(false);
    d.oe(false);
    d.pgm(false);
    d.address(0);
    d.data(0xFF);
    d.wait(2);
    d.vpp(HIGH_VOLTAGE);
    d.a9(HIGH_VOLTAGE);
    d.wait(2);
    d.pgm(true);
    d.wait(2);
    d.ce(true);
    d.wait(100000);
    d.ce(false);
    d.wait(2);
    d.pgm(false);
    ASSERT_RULE(b.c, "tCES_pins_any", "W27C020.pdf p.2");
    TEST_ASSERT_FALSE(b.c.has("tCES"));
}

void test_w27c020_erase(void) {
    Bench b(w27c020());
    std::fill(b.c.mem.begin(), b.c.mem.end(), 0x00);
    TEST_ASSERT_TRUE(w020_erase(b, HIGH_VOLTAGE));
    b.c.finish(b.d.t);
    ASSERT_CLEAN(b.c);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.erases);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x3FFFF]);
}

/* p.11 Smart Erase, then p.10 Smart Program with its final check at VCC. */
void test_w27c020_erase_and_program_in_one_command(void) {
    Bench b(w27c020());
    std::fill(b.c.mem.begin(), b.c.mem.end(), 0x00);
    TEST_ASSERT_TRUE(w020_erase(b, HIGH_VOLTAGE));
    TEST_ASSERT_TRUE(algorithm(b, 0x100, 4));
    b.c.finish(b.d.t);
    ASSERT_CLEAN(b.c);
}

/* Memory_Datasheets/18/AM27C256.pdf p.5 gives no count of pulses: a stop after any failed verify is
 * the FAIL exit, with no final check. */
void test_am27c256_stop_after_a_failed_verify(void) {
    Bench b(am27c256());
    b.c.pulses_needed[0x100] = 1000;
    TEST_ASSERT_FALSE(algorithm(b, 0x100, 4));
    b.c.finish(b.d.t);
    ASSERT_CLEAN(b.c);
}

void test_w27c020_erase_verify_with_vpp_at_vcc(void) {
    Bench b(w27c020());
    std::fill(b.c.mem.begin(), b.c.mem.end(), 0x00);
    w020_erase(b, LOGIC_HIGH);
    b.c.finish(b.d.t);
    ASSERT_ONLY_RULE(b.c, "erase_verify_mode", "Memory_Datasheets/47/W27C020.pdf p.2");
}

/* W27C020.pdf p.3 Table of Operating Modes: VPP at VPE is the Erase Verify
 * row, after an erase pulse. The pins of that row with no erase before them
 * are in no row: a read needs VPP at VCC. ce_low is the /CE level of the
 * part's Erase Verify row. */
void read_at_vpe_without_erase(Bench& b, bool ce_low) {
    PinDriver& d = b.d;
    std::fill(b.c.mem.begin(), b.c.mem.end(), 0xAA);
    d.ce(false);
    d.oe(false);
    d.pgm(false);
    d.address(0x100);
    d.wait(2);
    d.vpp(HIGH_VOLTAGE);
    d.wait(2);
    d.ce(ce_low);
    d.oe(true);
    d.wait(1);
    TEST_ASSERT_EQUAL_HEX8(0xAA, d.read());
    d.ce(false);
    d.oe(false);
    d.vpp(LOGIC_HIGH);
    d.wait(2);
    b.c.finish(b.d.t);
}

void test_w27c020_truth_table(void) {
    t27::Widths w;
    w.program_us = 100;
    w.erase_us = 100000;
    t27::check(w27c020(), w);
}

/* Memory_Datasheets/47/W27E040.pdf p.2 Erase Mode and Erase Verify Mode, p.11 Smart Erase: VPP
 * and A9 at VPE, /OE high, A0 and the other address pins low, data pins high,
 * one /CE low pulse of 100 ms; then the erase verify of every byte with VPP at
 * VPE, /CE high and /OE low. */
bool w27e040_erase(Bench& b, Level verify_vpp, bool verify_ce_low = false) {
    PinDriver& d = b.d;
    d.ce(false);
    d.oe(false);
    d.address(0);
    d.data(0xFF);
    d.wait(2);
    d.vpp(HIGH_VOLTAGE);
    d.a9(HIGH_VOLTAGE);
    d.wait(2); /* TVPS, TOES */
    d.ce(true);
    d.wait(100000); /* TPWE */
    d.ce(false);
    d.wait(2); /* TAHC */
    d.a9(LOGIC_LOW);
    d.vpp(verify_vpp);
    d.release();
    d.wait(2);
    d.ce(verify_ce_low);
    d.oe(true);
    bool pass = true;
    for (uint32_t a = 0; a < b.s.size; a++) {
        d.address(a);
        d.wait(1);
        if (d.read() != 0xFF) {
            pass = false;
            break;
        }
    }
    d.ce(false);
    d.oe(false);
    d.vpp(LOGIC_HIGH);
    d.wait(2);
    return pass;
}

void run_eprom27c_tests(void) {
#define EPROM27C_RUN(name, spec, flow)       \
    RUN_TEST(test_##name##_algorithm);       \
    RUN_TEST(test_##name##_read);            \
    RUN_TEST(test_##name##_program_inhibit); \
    RUN_TEST(test_##name##_no_final_check);  \
    RUN_TEST(test_##name##_two_pulses_without_a_verify);
    EPROM27C_PARTS(EPROM27C_RUN)
#undef EPROM27C_RUN
    RUN_TEST(test_am27c256_identifier);
    RUN_TEST(test_am27c040_identifier);
    RUN_TEST(test_m27c801_identifier);
    RUN_TEST(test_w27c020_identifier);
    RUN_TEST(test_m27c801_pulse_limit);
    RUN_TEST(test_w27c020_pulse_limit);
    RUN_TEST(test_am27c256_no_pulse_limit_in_the_datasheet);
    RUN_TEST(test_am27c256_read_with_vpp_on_programs_nothing);
    RUN_TEST(test_m27c801_program_without_margin_mode);
    RUN_TEST(test_m27c801_margin_mode_not_reset);
    RUN_TEST(test_am27c256_truth_table);
    RUN_TEST(test_am27c040_truth_table);
    RUN_TEST(test_m27c801_truth_table);
    RUN_TEST(test_w27c020_truth_table);
    RUN_TEST(test_w27c020_erase);
    RUN_TEST(test_pins_any_erase_begins_on_ce);
    RUN_TEST(test_w27c020_erase_verify_with_vpp_at_vcc);
    RUN_TEST(test_w27c020_erase_and_program_in_one_command);
    RUN_TEST(test_am27c256_stop_after_a_failed_verify);
}
