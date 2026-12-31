/* Self-tests of the RURP shield (shields/): each latch bit reaches the socket
 * pin that the schematic of the revision shows. */

#include <unity.h>

#include "../chips/eeprom28c_parts.h"
#include "../chips/eprom27_parts.h"
#include "../harness/patterns.h"
#include "../shields/rurp_board.h"
#include "../socket/pin_driver.h"
#include "selftest.h"
#include "spy.h"

using namespace ds;

namespace {

RurpBoard& shield(Shield s) {
    static RurpBoard boards[kShieldCount] = {RurpBoard(kShields[0]), RurpBoard(kShields[1]), RurpBoard(kShields[2])};
    return boards[s];
}

void latch(RurpBoard& b, RurpBoard::Latch which, uint8_t byte) {
    b.drive_data(byte);
    b.latch_enable(which, true);
    b.latch_enable(which, false);
}

void control(RurpBoard& b, uint8_t byte) { latch(b, RurpBoard::LATCH_CONTROL, byte); }

bool high(const RurpBoard& b, int pin) { return b.levels().level(pin) == LOGIC_HIGH; }

/* A part with `pins` pins and VPP on the DIP pin (0: none). */
std::string connect(RurpBoard& b, uint8_t pins, uint8_t vpp) {
    static Pinout p;
    p.pins = pins;
    return b.connect(PartInfo{&p, vpp ? socket_pin(vpp, pins) : (uint8_t)0});
}

const Shield kAll[] = {SHIELD_REV_0_1, SHIELD_REV_2_0, SHIELD_REV_2_2};

}  // namespace

/* A0..A7 from the LSB latch and A8..A15 from the MSB latch, on the pins of a
 * 32-pin JEDEC memory. */
void test_shield_low_address_lines(void) {
    const int pin[16] = {12, 11, 10, 9, 8, 7, 6, 5, 27, 26, 23, 25, 4, 28, 29, 3};
    for (const Shield s : kAll) {
        RurpBoard& b = shield(s);
        for (int line = 0; line < 16; line++) {
            TEST_ASSERT_EQUAL_STRING("", connect(b, 32, 0).c_str());
            const RurpBoard::Latch which = line < 8 ? RurpBoard::LATCH_LSB : RurpBoard::LATCH_MSB;
            latch(b, which, (uint8_t)(1u << (line % 8)));
            for (int other = 0; other < 16; other++) {
                TEST_ASSERT_EQUAL_MESSAGE(other == line, high(b, pin[other]), b.name());
            }
        }
    }
}

/* The control latch: Rev 0/1 has A16 on Q0 and A18 on Q5; Rev 2.x has A16 on
 * Q5 and A18 on Q3. A17 is Q4 and line 22 is Q6 on each. */
void test_shield_control_lines(void) {
    const struct { Shield s; uint8_t bit; int pin; } rows[] = {
        {SHIELD_REV_0_1, kQ0VpeToVpp, 2}, {SHIELD_REV_0_1, kQ4A17, 30}, {SHIELD_REV_0_1, kQ5A16, 1}, {SHIELD_REV_0_1, kQ6Rw, 31},
        {SHIELD_REV_2_0, kQ5A16, 2}, {SHIELD_REV_2_0, kQ4A17, 30}, {SHIELD_REV_2_0, kQ3P1Vpp, 1}, {SHIELD_REV_2_0, kQ6Rw, 31},
        {SHIELD_REV_2_2, kQ5A16, 2}, {SHIELD_REV_2_2, kQ4A17, 30}, {SHIELD_REV_2_2, kQ3P1Vpp, 1}, {SHIELD_REV_2_2, kQ6Rw, 31},
    };
    for (const auto& r : rows) {
        RurpBoard& b = shield(r.s);
        connect(b, 32, 0);
        control(b, r.bit);
        for (int pin : {1, 2, 30, 31}) {
            TEST_ASSERT_EQUAL_MESSAGE(pin == r.pin, high(b, pin), b.name());
        }
    }
}

/* A latch follows the data bus while its enable pin is high, and holds the
 * byte after that. */
void test_shield_latch_is_transparent(void) {
    RurpBoard& b = shield(SHIELD_REV_2_2);
    connect(b, 32, 0);
    b.latch_enable(RurpBoard::LATCH_LSB, true);
    b.drive_data(0x01);
    TEST_ASSERT_TRUE(high(b, 12));
    b.drive_data(0x00);
    TEST_ASSERT_FALSE(high(b, 12));
    b.drive_data(0x01);
    b.latch_enable(RurpBoard::LATCH_LSB, false);
    b.drive_data(0x00);
    TEST_ASSERT_TRUE(high(b, 12));
}

/* VPP through the drop resistor and VPE used as VPP give the part the same
 * signal. With the regulator off, the route feeds +5 V. */
void test_shield_vpe_as_vpp_is_the_high_voltage(void) {
    for (const Shield s : kAll) {
        RurpBoard& b = shield(s);
        for (const uint8_t drop : {(uint8_t)0, (uint8_t)kQ0VpeToVpp}) {
            connect(b, 28, 22); /* VPP on /OE */
            control(b, kQ2VpeOe | kQ7RegOn | drop);
            TEST_ASSERT_EQUAL_MESSAGE(HIGH_VOLTAGE, b.levels().level(24), b.name());
            connect(b, 28, 1); /* VPP on pin 1 */
            control(b, kQ3P1Vpp | kQ7RegOn | drop);
            TEST_ASSERT_EQUAL_MESSAGE(HIGH_VOLTAGE, b.levels().level(3), b.name());
            control(b, kQ1A9Vpp | kQ7RegOn | drop);
            TEST_ASSERT_EQUAL_MESSAGE(HIGH_VOLTAGE, b.levels().level(26), b.name());
            control(b, kQ1A9Vpp | drop);
            TEST_ASSERT_EQUAL_MESSAGE(LOGIC_HIGH, b.levels().level(26), b.name());
        }
    }
}

/* A route that stays on with the regulator off holds A9 and /OE high at the
 * part. */
void test_shield_fed_pins_are_high_at_the_part(void) {
    for (const Shield s : kAll) {
        RurpBoard& b = shield(s);
        Spy chip;
        attach(chip, am27c256().pinout, b);
        latch(b, RurpBoard::LATCH_LSB, 0);
        latch(b, RurpBoard::LATCH_MSB, 0);
        b.set_oe(false);
        control(b, kQ1A9Vpp);
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(0x0200, pins_now().address, b.name());
        TEST_ASSERT_TRUE_MESSAGE(pins_now().oe_low, b.name());
        control(b, kQ2VpeOe);
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(0, pins_now().address, b.name());
        TEST_ASSERT_FALSE_MESSAGE(pins_now().oe_low, b.name());
        b.set_oe(true);
        detach();
    }
}

/* A pair of swapped address lines gives other data at some address, up to
 * 1 Mbyte and for each smaller part. */
void test_address_pattern_shows_swapped_lines(void) {
    for (int high_line = 1; high_line < 20; high_line++) {
        for (int low_line = 0; low_line < high_line; low_line++) {
            bool seen = false;
            for (uint32_t a = 0; !seen && a < (2u << high_line); a++) {
                const uint32_t differ = ((a >> high_line) ^ (a >> low_line)) & 1u;
                seen = address_pattern(a) != address_pattern(a ^ (differ << high_line) ^ (differ << low_line));
            }
            TEST_ASSERT_TRUE(seen);
        }
    }
}

/* The regulator alone, with no route on, reaches no pin. */
void test_shield_no_route_no_high_voltage(void) {
    for (const Shield s : kAll) {
        connect(shield(s), 32, 1);
        control(shield(s), kQ7RegOn);
        TEST_ASSERT_EQUAL_HEX32(0, (uint32_t)shield(s).levels().high_voltage);
        control(shield(s), kQ7RegOn | kQ3P1Vpp);
        TEST_ASSERT_EQUAL_HEX32(1u << 1, (uint32_t)shield(s).levels().high_voltage);
    }
    /* A part with VPP on /OE has no jumper from the P1 node to a pin. */
    connect(shield(SHIELD_REV_2_2), 28, 22);
    control(shield(SHIELD_REV_2_2), kQ7RegOn | kQ3P1Vpp);
    TEST_ASSERT_EQUAL_HEX32(0, (uint32_t)shield(SHIELD_REV_2_2).levels().high_voltage);
}

/* JP4 to socket pin 25, the VPP pin of a 2716, exists only on Rev 2.2/2.3. */
void test_shield_vpp_of_a_2716(void) {
    TEST_ASSERT_NOT_EQUAL(0, connect(shield(SHIELD_REV_0_1), 24, 21).size());
    TEST_ASSERT_NOT_EQUAL(0, connect(shield(SHIELD_REV_2_0), 24, 21).size());
    TEST_ASSERT_EQUAL_STRING("", connect(shield(SHIELD_REV_2_2), 24, 21).c_str());
}

/* The VCC pin: always on with a Rev 0/1 jumper; on Rev 2.x line 20 switches
 * it for a 28-pin part, and line 13 for a 24-pin part. */
void test_shield_vcc(void) {
    connect(shield(SHIELD_REV_0_1), 28, 0);
    TEST_ASSERT_TRUE(high(shield(SHIELD_REV_0_1), 30));
    connect(shield(SHIELD_REV_0_1), 24, 0);
    TEST_ASSERT_TRUE(high(shield(SHIELD_REV_0_1), 28));
    for (const Shield s : {SHIELD_REV_2_0, SHIELD_REV_2_2}) {
        RurpBoard& b = shield(s);
        connect(b, 28, 0);
        TEST_ASSERT_FALSE(high(b, 30));
        control(b, kQ4A17);
        TEST_ASSERT_TRUE(high(b, 30));
        connect(b, 24, 0);
        TEST_ASSERT_FALSE(high(b, 28));
        latch(b, RurpBoard::LATCH_MSB, 0x20);
        TEST_ASSERT_TRUE(high(b, 28));
        TEST_ASSERT_TRUE(high(b, 32));
    }
}

/* The drop resistor gives at most 17.5 V (RurpBoard::check_route()). A
 * command that needs more must put VPE on the VPP pin, with Q0 off. The rule
 * is for the VPP pin only, and only while the regulator is on. */
void test_shield_vpp_route_above_the_drop_ceiling(void) {
    const auto route = [](RurpBoard& b, uint8_t vpp, uint16_t mv, uint8_t bits) {
        connect(b, 28, vpp);
        b.start_command(mv);
        control(b, bits);
        return b.take_violations();
    };
    for (const Shield s : kAll) {
        RurpBoard& b = shield(s);
        std::vector<Violation> v = route(b, 1, 21000, kQ3P1Vpp | kQ7RegOn | kQ0VpeToVpp);
        TEST_ASSERT_EQUAL_MESSAGE(1, v.size(), b.name());
        TEST_ASSERT_EQUAL_STRING("vpp_route", v[0].key.c_str());
        TEST_ASSERT_TRUE(v[0].rule.find("21000 mV") != std::string::npos);
        TEST_ASSERT_TRUE(v[0].rule.find("Memory_Datasheets/07/RURP_Rev2.3.kicad_sch") != std::string::npos);
        control(b, kQ7RegOn);
        control(b, kQ3P1Vpp | kQ7RegOn | kQ0VpeToVpp);
        TEST_ASSERT_EQUAL_MESSAGE(0, b.take_violations().size(), "once per command");
        /* VPP on /OE (G/VPP). */
        TEST_ASSERT_EQUAL_MESSAGE(1, route(b, 22, 21000, kQ2VpeOe | kQ7RegOn | kQ0VpeToVpp).size(), b.name());
        /* VPE on the VPP pin. */
        TEST_ASSERT_EQUAL_MESSAGE(0, route(b, 1, 21000, kQ3P1Vpp | kQ7RegOn).size(), b.name());
        /* At or below the ceiling the drop route is right. */
        TEST_ASSERT_EQUAL_MESSAGE(0, route(b, 1, 17500, kQ3P1Vpp | kQ7RegOn | kQ0VpeToVpp).size(), b.name());
        TEST_ASSERT_EQUAL_MESSAGE(0, route(b, 1, 12000, kQ3P1Vpp | kQ7RegOn | kQ0VpeToVpp).size(), b.name());
        /* The rail on A9 only. */
        TEST_ASSERT_EQUAL_MESSAGE(0, route(b, 1, 21000, kQ1A9Vpp | kQ7RegOn | kQ0VpeToVpp).size(), b.name());
        /* The regulator off: +5 V on the route. */
        TEST_ASSERT_EQUAL_MESSAGE(0, route(b, 1, 21000, kQ3P1Vpp | kQ0VpeToVpp).size(), b.name());
    }
}

/* The measured voltage is always the one that the command asks for. */
void test_shield_measured_voltage(void) {
    RurpBoard& b = shield(SHIELD_REV_2_2);
    connect(b, 28, 1);
    b.start_command(12500);
    TEST_ASSERT_EQUAL_UINT16(5000, b.measure_rail_mv());
    control(b, kQ7RegOn);
    TEST_ASSERT_EQUAL_UINT16(12500, b.measure_rail_mv());
    control(b, kQ7RegOn | kQ0VpeToVpp);
    TEST_ASSERT_EQUAL_UINT16(12500, b.measure_rail_mv());
}

/* Rev 2.x cannot give VCC on socket pin 1 while the rail is on for A9. */
void test_shield_limit(void) {
    connect(shield(SHIELD_REV_2_2), 32, 1);
    TEST_ASSERT_NOT_EQUAL(0, shield(SHIELD_REV_2_2).limit("id_vpp").size());
    TEST_ASSERT_EQUAL_STRING("", shield(SHIELD_REV_2_2).limit("tDH").c_str());
    connect(shield(SHIELD_REV_2_2), 28, 1);
    TEST_ASSERT_EQUAL_STRING("", shield(SHIELD_REV_2_2).limit("id_vpp").c_str());
    connect(shield(SHIELD_REV_0_1), 32, 1);
    TEST_ASSERT_EQUAL_STRING("", shield(SHIELD_REV_0_1).limit("id_vpp").c_str());
}

/* Each profile: the schematic puts D0..D7 of the latches and of the part on
 * one net, so a pulse that must begin on /PGM is a limit (tCES). tDS and
 * tDH stay failures. Two pulse kinds are not limits. A pulse of an overlap
 * part (pgm_overlap) can begin on /CE, with /PGM already low, so /PGM does
 * not change while /CE is low. An erase pulse with the data pins at X
 * (erase_pins_any) has no tDS check, so it can begin on /PGM. */
void test_shield_tces_limit(void) {
    EpromSpec overlap = m27c1001();
    overlap.pgm_overlap = true;
    Eprom27 o(overlap);
    PinDriver od(o, false);
    od.vpp(HIGH_VOLTAGE);
    od.wait(2);
    od.ce(true);
    od.wait(1); /* tCES is 2 us */
    od.pgm(true);
    od.wait(100);
    od.pgm(false);
    od.ce(false);

    EpromSpec any = w27c020();
    any.erase_pins_any = true;
    Eprom27 e(any);
    PinDriver ed(e, false);
    ed.vpp(HIGH_VOLTAGE);
    ed.a9(HIGH_VOLTAGE);
    ed.wait(2);
    ed.pgm(true);
    ed.wait(2);
    ed.ce(true); /* the erase pulse begins on /CE */
    ed.wait(100000);
    ed.ce(false);
    ed.pgm(false);

    TEST_ASSERT_TRUE(o.has("tCES_overlap"));
    TEST_ASSERT_TRUE(e.has("tCES_pins_any"));
    for (int r = 0; r < kShieldCount; r++) {
        RurpBoard& b = shield(static_cast<Shield>(r));
        connect(b, 28, 1);
        TEST_ASSERT_NOT_EQUAL(0, b.limit("tCES").size());
        TEST_ASSERT_EQUAL_STRING("", b.limit("tDS").c_str());
        TEST_ASSERT_EQUAL_STRING("", b.limit("tDH").c_str());
        for (const Violation& v : o.violations) {
            TEST_ASSERT_EQUAL_STRING_MESSAGE("", b.limit(v.key).c_str(), v.key.c_str());
        }
        for (const Violation& v : e.violations) {
            TEST_ASSERT_EQUAL_STRING_MESSAGE("", b.limit(v.key).c_str(), v.key.c_str());
        }
    }
}

/* The shield and the socket together: a part gets its address and VCC. */
void test_shield_drives_a_part(void) {
    Spy chip;
    RurpBoard& b = shield(SHIELD_REV_2_2);
    attach(chip, at28c256().pinout, b);
    TEST_ASSERT_FALSE(chip.vcc_on);
    control(b, kQ4A17);
    latch(b, RurpBoard::LATCH_LSB, 0x34);
    latch(b, RurpBoard::LATCH_MSB, 0x52); /* A14 is line 15; line 14 is /WE */
    b.release_data();
    TEST_ASSERT_TRUE(chip.vcc_on);
    TEST_ASSERT_EQUAL_HEX32(0x1234, pins_now().address);
    TEST_ASSERT_FALSE(pins_now().we_low);
    b.set_ce(false);
    b.set_oe(false);
    TEST_ASSERT_EQUAL_HEX8(0x5A, sample_data());
}

void run_shield_tests(void) {
    RUN_TEST(test_shield_low_address_lines);
    RUN_TEST(test_shield_control_lines);
    RUN_TEST(test_shield_latch_is_transparent);
    RUN_TEST(test_shield_vpe_as_vpp_is_the_high_voltage);
    RUN_TEST(test_shield_no_route_no_high_voltage);
    RUN_TEST(test_shield_vpp_of_a_2716);
    RUN_TEST(test_shield_vcc);
    RUN_TEST(test_shield_measured_voltage);
    RUN_TEST(test_shield_vpp_route_above_the_drop_ceiling);
    RUN_TEST(test_shield_limit);
    RUN_TEST(test_shield_tces_limit);
    RUN_TEST(test_shield_drives_a_part);
    RUN_TEST(test_shield_fed_pins_are_high_at_the_part);
    RUN_TEST(test_address_pattern_shows_swapped_lines);
}
