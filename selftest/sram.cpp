/*
 * Self-tests of the SRAM and F-RAM model (chips/sram.h) with the
 * specs of sram_parts.h. A pin driver (socket/pin_driver.h) plays each
 * waveform as the datasheet draws it.
 *
 * For each row of the feature matrix, a reference test does the function as
 * the datasheet shows: the model records no violation and gives the
 * documented result. For each rule(...) call of the model, a negative test
 * breaks that one rule: it fires, with its page.
 */

#include <unity.h>

#include "../chips/sram_parts.h"
#include "../socket/pin_driver.h"
#include "selftest.h"

#include <string>

using namespace ds;

namespace {

const int kCs2Line = 13;

struct Bench {
    explicit Bench(const SramSpec& spec) : c(spec), d(c, false) {
        d.dip(1ull << kCs2Line);
    }
    Sram c;
    PinDriver d;

    /* A read: /CE low, /OE low, read, both high. */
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
    /* HM6264A p.7 Write Timing Waveform (1): /CE low, then a /WE pulse. The
     * data is valid tDW before the end of the write (p.6), so it can change
     * while /WE is low. */
    void we_write(uint32_t a, uint8_t v) {
        d.address(a);
        d.ce(true);
        d.data((uint8_t)~v);
        d.we(true);
        d.data(v);
        d.wait(1);
        d.we(false);
        d.ce(false);
        d.release();
    }
};

}  // namespace

/* Each fault of a March test changes only the bits that it names. */
void test_hm6116_cell_faults(void) {
    typedef Sram::CellFault F;
    const struct {
        F fault;
        uint8_t first, second; /* what the bytes 10h and 20h hold after 00h, FFh, 00h, FFh, 0Fh */
        uint8_t victim_after_00h;
    } cases[] = {
        {{F::NO_RISE, 0x10, 0, 0x01}, 0x0E, 0x0F, 0x00},
        {{F::NO_FALL, 0x10, 0, 0x80}, 0x8F, 0x0F, 0x80},
        {{F::SHORTED_DATA_PINS, 0, 0, 0x81}, 0x0E, 0x0E, 0x00},
    };
    for (const auto& k : cases) {
        Bench b(hm6116());
        b.c.fault = k.fault;
        for (uint8_t v : {0x00, 0xFF, 0x00, 0xFF, 0x0F}) {
            b.we_write(0x10, v);
            b.we_write(0x20, v);
        }
        TEST_ASSERT_EQUAL_HEX8(k.first, b.read(0x10));
        TEST_ASSERT_EQUAL_HEX8(k.second, b.read(0x20));
        b.we_write(0x10, 0xFF);
        b.we_write(0x10, 0x00);
        TEST_ASSERT_EQUAL_HEX8(k.victim_after_00h, b.read(0x10));
    }
    for (F::Kind kind : {F::COUPLING_INVERTS, F::COUPLING_CLEARS}) {
        Bench b(hm6116());
        b.c.fault = {kind, 0x10, 0x20, 0x01};
        b.we_write(0x20, 0x00);
        b.we_write(0x10, 0xFF);
        b.we_write(0x20, 0x01); /* the bit rises */
        TEST_ASSERT_EQUAL_HEX8(0xFE, b.read(0x10));
        b.we_write(0x20, 0x01); /* no change */
        b.we_write(0x20, 0x00);
        TEST_ASSERT_EQUAL_HEX8(0xFE, b.read(0x10));
        b.we_write(0x20, 0x01);
        TEST_ASSERT_EQUAL_HEX8(kind == F::COUPLING_INVERTS ? 0xFF : 0xFE, b.read(0x10));
    }
}

/* ------------------------------------------- the parts of folders 01-40 */

/* The rule fired with the page of the spec, and no other rule did. */
static void assert_only_rule(const Chip& c, const char* key, const char* cite) {
    TEST_ASSERT_TRUE_MESSAGE(c.has(key), (std::string("rule ") + key + " did not fire; " + all_text(c)).c_str());
    TEST_ASSERT_TRUE_MESSAGE(c.text_of(key).find(cite) != std::string::npos,
                             (c.text_of(key) + " does not cite " + cite).c_str());
    for (const Violation& v : c.violations) {
        TEST_ASSERT_EQUAL_STRING_MESSAGE(key, v.key.c_str(), all_text(c).c_str());
    }
}

/* The top RAM address, below the clock registers. */
static uint32_t ram_top(const SramSpec& s) {
    return s.size - 1 - s.clock.regs;
}

/* The truth table: a /WE-controlled write and a read at three addresses. */
static void ref_read_and_write(const SramSpec& s) {
    Bench b(s);
    const uint32_t a[3] = {0, s.size / 2 + 0x23, ram_top(s)};
    for (uint32_t i = 0; i < 3; i++) {
        b.we_write(a[i], (uint8_t)(0x5A ^ i));
    }
    for (uint32_t i = 0; i < 3; i++) {
        TEST_ASSERT_EQUAL_HEX8((uint8_t)(0x5A ^ i), b.read(a[i]));
    }
    ASSERT_CLEAN(b.c);
}

/* A /CE-controlled write: /WE low first, then a /CE pulse. */
static void ref_ce_write(const SramSpec& s) {
    Bench b(s);
    b.d.write(0x41, 0xA5);
    b.d.release();
    TEST_ASSERT_EQUAL_HEX8(0xA5, b.read(0x41));
    ASSERT_CLEAN(b.c);
}

/* Data retention: the data is kept down to VDR. VCC off is below VDR: the
 * data is lost. */
static void ref_retention(const SramSpec& s) {
    if (!s.retention) {
        return;
    }
    Bench b(s);
    b.we_write(0x10, 0x3C);
    TEST_ASSERT_EQUAL_HEX8(0x3C, b.read(0x10));
    b.d.vcc(LOGIC_LOW);
    b.d.vcc(LOGIC_HIGH);
    TEST_ASSERT_NOT_EQUAL(0x3C, b.read(0x10));
    ASSERT_CLEAN(b.c);
}

/* The power-fail protection: below VPFD (VCC off) the inputs are "don't
 * care" and the outputs are off; after VCC is back, the part stays
 * deselected for tREC. The battery keeps the data. */
static void ref_power_fail(const SramSpec& s) {
    if (!s.power_fail) {
        return;
    }
    Bench b(s);
    b.we_write(0x10, 0x3C);
    b.d.vcc(LOGIC_LOW);
    b.d.wait(s.wpt_us + 1);
    b.we_write(0x10, 0xC3);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.read(0x10), "the outputs are off below VPFD");
    b.d.vcc(LOGIC_HIGH);
    b.d.wait(s.trec_us + 1);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x3C, b.read(0x10), "the write below VPFD was ignored");
    ASSERT_CLEAN(b.c);
}

/* /CE low in tREC after VCC is back: the part stays deselected, and the
 * access breaks "tREC". */
static void ref_trec(const SramSpec& s) {
    if (!s.power_fail || !s.trec_us) {
        return;
    }
    Bench b(s);
    b.d.vcc(LOGIC_LOW);
    b.d.wait(s.wpt_us + 1);
    b.d.vcc(LOGIC_HIGH);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.read(0x10), "deselected for tREC");
    assert_only_rule(b.c, "tREC", s.cite_pf);
}

/* /CE low longer than tCA max. */
static void ref_ce_low_max(const SramSpec& s) {
    if (!s.ce_low_max_us) {
        return;
    }
    Bench b(s);
    b.d.address(0);
    b.d.ce(true);
    b.d.wait(s.ce_low_max_us + 1);
    b.d.ce(false);
    assert_only_rule(b.c, "ce_low_max", s.cite_ce_low);
}

/* The clock: ST = 0 starts the oscillator, the registers count once per
 * second; with W = 1 the registers take a time, W = 0 loads it and every
 * register rolls over at the end of the year. */
static void ref_clock_counts(const SramSpec& s) {
    if (!s.clock.regs) {
        return;
    }
    Bench b(s);
    const uint32_t tb = s.size - 8;
    b.we_write(tb + 1, 0x00); /* ST = 0 */
    b.d.wait(1000001);
    TEST_ASSERT_EQUAL_HEX8(0x01, b.read(tb + 1));
    b.we_write(tb, 0x80); /* W */
    const uint8_t t[8] = {0x80, 0x59, 0x59, 0x23, 0x07, 0x31, 0x12, 0x99};
    for (uint32_t i = 1; i < 8; i++) {
        b.we_write(tb + i, t[i]);
    }
    b.we_write(tb, 0x00);
    b.d.wait(1000001);
    const uint8_t want[8] = {0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x00};
    for (uint32_t i = 1; i < 8; i++) {
        TEST_ASSERT_EQUAL_HEX8(want[i], b.read(tb + i));
    }
    ASSERT_CLEAN(b.c);
}

/* R = 1 halts the update of the registers; the counters go on. */
static void ref_clock_read_bit(const SramSpec& s) {
    if (!s.clock.regs) {
        return;
    }
    Bench b(s);
    const uint32_t tb = s.size - 8;
    b.we_write(tb + 1, 0x00);
    b.we_write(tb, 0x40); /* R */
    b.d.wait(2000002);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(tb + 1));
    b.we_write(tb, 0x00);
    b.d.wait(1000000);
    TEST_ASSERT_EQUAL_HEX8(0x03, b.read(tb + 1));
    ASSERT_CLEAN(b.c);
}

/* A 1 in a "0 = Must be set to '0'" bit (minutes D7). */
static void ref_clock_reserved_bit(const SramSpec& s) {
    if (!s.clock.regs) {
        return;
    }
    Bench b(s);
    b.we_write(s.size - 6, 0x80);
    assert_only_rule(b.c, "clock_reserved_bit", s.cite_clock);
}

/* FT = 1 with the oscillator running: DQ0 of the seconds register toggles
 * at 512 Hz. */
static void ref_clock_ft(const SramSpec& s) {
    if (s.clock.ft != ClockSpec::FT_DQ0) {
        return;
    }
    Bench b(s);
    const uint32_t tb = s.size - 8;
    b.we_write(tb + 1, 0x00);
    b.we_write(tb + 4, 0x41);
    const uint8_t v1 = b.read(tb + 1);
    b.d.wait(977);
    const uint8_t v2 = b.read(tb + 1);
    TEST_ASSERT_NOT_EQUAL(v1 & 1, v2 & 1);
    b.we_write(tb + 4, 0x01);
    ASSERT_CLEAN(b.c);
}

#define SRAM_PART_SELFTESTS(name, SPEC)                                         \
    void test_##name##_read_and_write(void) { ref_read_and_write(SPEC); }      \
    void test_##name##_ce_write(void) { ref_ce_write(SPEC); }                  \
    void test_##name##_retention(void) { ref_retention(SPEC); }                \
    void test_##name##_power_fail(void) { ref_power_fail(SPEC); }              \
    void test_##name##_trec(void) { ref_trec(SPEC); }                          \
    void test_##name##_ce_low_max(void) { ref_ce_low_max(SPEC); }              \
    void test_##name##_clock_counts(void) { ref_clock_counts(SPEC); }          \
    void test_##name##_clock_read_bit(void) { ref_clock_read_bit(SPEC); }      \
    void test_##name##_clock_reserved_bit(void) { ref_clock_reserved_bit(SPEC); } \
    void test_##name##_clock_ft(void) { ref_clock_ft(SPEC); }

#define SRAM_PART_RUN(name)                     \
    RUN_TEST(test_##name##_read_and_write);     \
    RUN_TEST(test_##name##_ce_write);           \
    RUN_TEST(test_##name##_retention);          \
    RUN_TEST(test_##name##_power_fail);         \
    RUN_TEST(test_##name##_trec);               \
    RUN_TEST(test_##name##_ce_low_max);         \
    RUN_TEST(test_##name##_clock_counts);       \
    RUN_TEST(test_##name##_clock_read_bit);     \
    RUN_TEST(test_##name##_clock_reserved_bit); \
    RUN_TEST(test_##name##_clock_ft)

#define SRAM_PARTS(X) X(hm6116) X(hm62256b) X(hm628128d) X(ds1245ab) X(fm1608)

#define SRAM_DEFINE(name) SRAM_PART_SELFTESTS(name, name())
SRAM_PARTS(SRAM_DEFINE)
#undef SRAM_DEFINE

/* --------------------------------------------- M48T35AY, M48Z35AY */

/* With a low battery, the first write after power-up is blocked, and the
 * flag clears. */
static void ref_bok(const SramSpec& s) {
    Bench b(s);
    b.c.battery_low = true;
    b.d.vcc(LOGIC_LOW);
    b.d.vcc(LOGIC_HIGH);
    b.d.wait(s.trec_us + 1);
    b.we_write(0x10, 0x11);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0x10), "the first write is blocked");
    b.we_write(0x10, 0x11);
    TEST_ASSERT_EQUAL_HEX8(0x11, b.read(0x10));
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------------ FM1208 */

static const int kDnvLine = 9;

static void dnv(Bench& b, bool high) {
    b.d.dip((1ull << kCs2Line) | (high ? 1ull << kDnvLine : 0));
}

/* ----------------------------------------------------- FM1608, FM1808 */

/* p.8 note 1: VDD to 0 V for 1 us, then back: a good power cycle. */
static void ref_power_cycle(const SramSpec& s) {
    Bench b(s);
    b.d.vcc(LOGIC_LOW);
    b.d.wait(1);
    b.d.vcc(LOGIC_HIGH);
    ASSERT_CLEAN(b.c);
}

void test_fm1608_power_cycle(void) { ref_power_cycle(fm1608()); }

/* VDD off and back in the same us: less than tPOFF at 0 V. */
void test_sram_rule_power_cycle(void) {
    Bench b(fm1608());
    b.d.vcc(LOGIC_LOW);
    b.d.vcc(LOGIC_HIGH);
    assert_only_rule(b.c, "power_cycle", "Memory_Datasheets/40/FM1608.pdf p.8");
}

/* The first power-up of a part in the socket is not a power cycle: the part
 * was at 0 V before it. The first pin state has VCC off, the next has VCC on
 * at the same time. */
void test_fm1608_first_power_up_is_not_a_power_cycle(void) {
    Sram c(fm1608());
    Pins p{};
    p.vcc = LOGIC_LOW;
    p.vpp = LOGIC_LOW;
    p.a9 = LOGIC_LOW;
    p.oe = LOGIC_HIGH;
    p.data = 0xFF;
    c.pins(p, 0);
    p.vcc = LOGIC_HIGH;
    c.pins(p, 0);
    ASSERT_CLEAN(c);
}

/* ------------------------------------------------- the truth tables */

/* The adapter of a part: the select lines of the spec (CS2, E2, D/NV), the
 * cell store, and the count of the stored bytes as the result of a write. */
static TruthAdapter sram_truth(const SramSpec& s, uint64_t step_us, uint64_t pulse_us) {
    TruthAdapter a;
    const SramSpec* sp = &s;
    a.make = [sp] { return std::unique_ptr<Chip>(new Sram(*sp)); };
    a.cs2_pin = s.cs2_pin;
    a.aux_pin = s.dnv_pin;
    a.step_us = step_us;
    a.pulse_us = pulse_us;
    /* A row with VCC off: the time to the write protection (BQ401x tWPT,
     * M48T08 tPFX max; 0 for the other parts). */
    a.vcc_off_us = s.wpt_us;
    a.seed = [](Chip& c, uint32_t at, uint8_t v) {
        Sram& r = static_cast<Sram&>(c);
        r.cells[at % r.cells.size()] = v;
    };
    a.cell = [](Chip& c, uint32_t at) {
        Sram& r = static_cast<Sram&>(c);
        return r.cells[at % r.cells.size()];
    };
    a.did = [](Chip& c) { return static_cast<Sram&>(c).writes > 0; };
    return a;
}

/* A static RAM or an NV SRAM: each setup, hold and pulse time is in ns, so
 * 10 us between two pin changes and a 1 us pulse are longer than every
 * minimum. The parts have no maximum. */
#define SRAM_TRUTH_TEST(name, SPEC)                                                                    \
    void test_##name##_truth_table(void) { check_truth_table((SPEC).truth, sram_truth(SPEC, 10, 1)); }

/* An F-RAM: tCA max is 10,000 ns (FM1208 p.6, FM1608 p.8, FM1808 p.8), so
 * 1 us steps keep /CE low for less than 10 us. tWP and tCA min are below
 * 1 us. */
#define FRAM_TRUTH_TEST(name, SPEC)                                                                   \
    void test_##name##_truth_table(void) { check_truth_table((SPEC).truth, sram_truth(SPEC, 1, 1)); }

/* HM628128D p.3: CS2 on pin 30, here on bus line 13. */
static const SramSpec& hm628128d_cs2() {
    static SramSpec s = [] {
        SramSpec e = hm628128d();
        e.cs2_pin = kCs2Line;
        return e;
    }();
    return s;
}

SRAM_TRUTH_TEST(hm6116, hm6116())
SRAM_TRUTH_TEST(hm62256b, hm62256b())
SRAM_TRUTH_TEST(hm628128d, hm628128d_cs2())
SRAM_TRUTH_TEST(ds1245ab, ds1245ab())
FRAM_TRUTH_TEST(fm1608, fm1608())

#undef SRAM_TRUTH_TEST
#undef FRAM_TRUTH_TEST

/* ------------------------------------------------------ the pinouts */

/* Each spec with a DIP pinout: the pinout has every pin once (A0..An-1 of
 * the size, DQ0..DQ7, /CE, /OE, /WE, VCC, GND), and the pins of the
 * spec's functions: a CS2 column in the truth table and a CS2 (E2) pin,
 * a D/NV column and the DNV pin, an FT output and the IRQ/FT pin, a reset
 * output and the RST pin, an open-drain cite and an open-drain pin (INT,
 * RST, IRQ/FT, BL). */
static void assert_pinout_agrees(const SramSpec& s) {
    const Pinout& p = s.pinout;
    if (!p.cite) {
        return;
    }
    char m[200];
    snprintf(m, sizeof(m), "%s: %s", s.part, p.cite);
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(p.pins, (uint8_t)p.pin.size(), m);
    uint8_t bits = 0;
    while (((uint32_t)1 << bits) < s.size) bits++;
    for (int a = 0; a < 24; a++) {
        int count = 0;
        for (const std::string& n : p.pin) count += address_bit(n) == a ? 1 : 0;
        TEST_ASSERT_EQUAL_INT_MESSAGE(a < bits ? 1 : 0, count, (std::string(m) + ": A" + std::to_string(a)).c_str());
    }
    for (int d = 0; d < 8; d++) {
        int count = 0;
        for (const std::string& n : p.pin) count += numbered_token(n, "DQ") == d ? 1 : 0;
        TEST_ASSERT_EQUAL_INT_MESSAGE(1, count, (std::string(m) + ": DQ" + std::to_string(d)).c_str());
    }
    for (const char* t : {"CE", "OE", "WE", "VCC", "GND"}) {
        TEST_ASSERT_NOT_EQUAL_MESSAGE(0, pin_with(p, t), (std::string(m) + ": no " + t).c_str());
    }
    bool cs2_column = false;
    bool aux_column = false;
    for (const TruthRow& r : s.truth.rows) {
        cs2_column = cs2_column || r.cs2 != T::X;
        aux_column = aux_column || r.aux != T::X;
    }
    TEST_ASSERT_EQUAL_MESSAGE(cs2_column, pin_with(p, "CS2") != 0, (std::string(m) + ": CS2").c_str());
    TEST_ASSERT_EQUAL_MESSAGE(aux_column, pin_with(p, "DNV") != 0, (std::string(m) + ": D/NV").c_str());
    TEST_ASSERT_EQUAL_MESSAGE(s.refresh_us != 0, pin_with(p, "DNV") != 0, (std::string(m) + ": D/NV").c_str());
    TEST_ASSERT_EQUAL_MESSAGE(s.clock.ft == ClockSpec::FT_PIN, pin_with(p, "FT") != 0, (std::string(m) + ": FT").c_str());
    TEST_ASSERT_EQUAL_MESSAGE(s.rst_out, pin_with(p, "RST") != 0, (std::string(m) + ": RST").c_str());
    const bool open_drain = pin_with(p, "INT") || pin_with(p, "RST") || pin_with(p, "IRQ") || pin_with(p, "BL");
    TEST_ASSERT_EQUAL_MESSAGE(s.cite_od != nullptr, open_drain, (std::string(m) + ": open drain").c_str());
}

void run_sram_tests(void) {
#define SRAM_RUN(name) SRAM_PART_RUN(name);
    SRAM_PARTS(SRAM_RUN)
#undef SRAM_RUN
    RUN_TEST(test_fm1608_power_cycle);
    RUN_TEST(test_sram_rule_power_cycle);
    RUN_TEST(test_fm1608_first_power_up_is_not_a_power_cycle);
    RUN_TEST(test_hm6116_truth_table);
    RUN_TEST(test_hm62256b_truth_table);
    RUN_TEST(test_hm628128d_truth_table);
    RUN_TEST(test_ds1245ab_truth_table);
    RUN_TEST(test_fm1608_truth_table);
    RUN_TEST(test_hm6116_cell_faults);
}
