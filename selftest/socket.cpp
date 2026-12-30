/* Self-tests of the virtual socket (socket/) with a board that sets each
 * socket pin by its number. */

#include <unity.h>

#include "../chips/eprom27_parts.h"
#include "../chips/sram_parts.h"
#include "selftest.h"
#include "spy.h"

using namespace ds;

namespace {

/* Socket pins: /CE 22, /OE 24, /WE of a 28-pin RAM 29, VCC 30, A9 26. */
struct TestBoard : public Board {
    SocketLevels now;
    std::string refuse;
    const char* id() const override { return "test"; }
    const char* name() const override { return "Test"; }
    std::string connect(const PartInfo&) override {
        now = SocketLevels();
        for (int pin : {22, 24, 29, 30, 32}) now.set(pin, true);
        return refuse;
    }
    SocketLevels levels() const override { return now; }
    void pin(int n, bool high) {
        now.set(n, high);
        board_changed();
    }
    void hv(int n, bool on) {
        now.high_voltage = on ? now.high_voltage | SocketLevels::pin_bit(n) : now.high_voltage & ~SocketLevels::pin_bit(n);
        board_changed();
    }
    void drive(uint8_t byte) {
        now.data = byte;
        now.data_driven = true;
        board_changed();
    }
    void release() {
        now.data_driven = false;
        board_changed();
    }
};

const int CE = 22, OE = 24, WE = 29, VCC = 30, A9 = 26, A0 = 12;

Pinout ram28() { return hm62256b().pinout; }

}  // namespace

/* The address of the part comes from its own pinout. */
void test_socket_address_from_the_pinout(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    TEST_ASSERT_EQUAL_HEX32(0, pins_now().address);
    for (uint8_t n = 1; n <= 28; n++) {
        const int a = address_bit(ram28().pin[n - 1]);
        if (a < 0) continue;
        b.pin(socket_pin(n, 28), true);
        TEST_ASSERT_EQUAL_HEX32(1u << a, pins_now().address);
        TEST_ASSERT_TRUE(pins_now().pin_high(n));
        b.pin(socket_pin(n, 28), false);
    }
}

void test_socket_read_gating(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    TEST_ASSERT_EQUAL_HEX8(0xFF, sample_data());
    b.pin(CE, false);
    TEST_ASSERT_EQUAL_HEX8(0xFF, sample_data());
    b.pin(CE, true);
    b.pin(OE, false);
    TEST_ASSERT_EQUAL_HEX8(0xFF, sample_data());
    b.pin(CE, false);
    TEST_ASSERT_EQUAL_HEX8(0x5A, sample_data());
    TEST_ASSERT_EQUAL(1, chip.reads);
    TEST_ASSERT_EQUAL_UINT64_MESSAGE(4, now_us(), "1 us for each read");
}

/* A /CE pulse with /OE and /WE high is a strobe with we_low false. A /CE
 * pulse with /OE low is a read cycle. */
void test_socket_ce_pulse(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    b.pin(CE, false);
    b.pin(CE, true);
    TEST_ASSERT_EQUAL(1, chip.strobes);
    TEST_ASSERT_FALSE(chip.s_we_low);
    b.pin(OE, false);
    b.pin(CE, false);
    b.pin(CE, true);
    TEST_ASSERT_EQUAL(1, chip.strobes);
}

/* The later fall latches the address, the first rise latches the data. */
static void write_cycle(int first, int last) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    b.pin(A0, true);
    b.drive(0xA5);
    b.pin(first, false);
    TEST_ASSERT_EQUAL(0, chip.strobes);
    elapse_us(5);
    const uint64_t fall = now_us();
    b.pin(last, false);
    b.pin(A0, false); /* after the address latch: no effect */
    b.drive(0x3C);
    elapse_us(7);
    const uint64_t rise = now_us();
    b.pin(last, true);
    b.pin(first, true);
    TEST_ASSERT_EQUAL_MESSAGE(1, chip.strobes, "the second rise is no second write");
    TEST_ASSERT_TRUE(chip.s_we_low);
    TEST_ASSERT_EQUAL_HEX32(1, chip.s_address);
    TEST_ASSERT_EQUAL_HEX8(0x3C, chip.s_data);
    TEST_ASSERT_EQUAL_UINT64(fall, chip.s_start);
    TEST_ASSERT_EQUAL_UINT64(rise, chip.s_end);
}

void test_socket_ce_controlled_write(void) { write_cycle(WE, CE); }
void test_socket_we_controlled_write(void) { write_cycle(CE, WE); }

void test_socket_oe_low_stops_the_write(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    b.pin(WE, false);
    b.pin(CE, false);
    b.pin(OE, false);
    b.pin(CE, true);
    TEST_ASSERT_EQUAL(0, chip.strobes);
}

void test_socket_bus_contention(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    b.drive(0x33);
    b.pin(OE, false);
    TEST_ASSERT_FALSE(chip.has("bus_contention"));
    b.pin(CE, false);
    TEST_ASSERT_TRUE(chip.has("bus_contention"));
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x33, sample_data(), "the programmer reads its own byte");
    TEST_ASSERT_EQUAL(0, chip.reads);
    b.release();
    TEST_ASSERT_EQUAL_HEX8(0x5A, sample_data());
}

/* A high voltage is right only on the pins that the datasheet names. */
void test_socket_stray_high_voltage(void) {
    TestBoard b;
    Spy none;
    attach(none, ram28(), b);
    b.hv(A9, true);
    TEST_ASSERT_TRUE(none.has("stray_hv"));
    TEST_ASSERT_TRUE_MESSAGE(none.text_of("stray_hv").find("(A9)") != std::string::npos, none.text_of("stray_hv").c_str());
    Spy a9;
    a9.hv_pins = HV_A9;
    attach(a9, ram28(), b);
    b.hv(A9, true);
    TEST_ASSERT_FALSE(a9.has("stray_hv"));
    TEST_ASSERT_EQUAL(HIGH_VOLTAGE, pins_now().a9);
    b.hv(OE, true);
    TEST_ASSERT_TRUE(a9.has("stray_hv"));
    Spy oe;
    oe.hv_pins = HV_OE;
    attach(oe, ram28(), b);
    b.hv(OE, true);
    TEST_ASSERT_FALSE(oe.has("stray_hv"));
    Spy vpp(1);
    attach(vpp, ram28(), b);
    b.hv(socket_pin(1, 28), true);
    TEST_ASSERT_FALSE(vpp.has("stray_hv"));
    TEST_ASSERT_EQUAL(HIGH_VOLTAGE, pins_now().vpp);
}

void test_socket_vcc_off(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    b.pin(VCC, false);
    TEST_ASSERT_FALSE(chip.vcc_on);
    TEST_ASSERT_FALSE(chip.has("vcc_off"));
    b.pin(OE, false);
    b.pin(CE, false);
    TEST_ASSERT_TRUE(chip.has("vcc_off"));
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, sample_data(), "a part with no VCC drives nothing");
    b.pin(CE, true);
    elapse_us(100);
    b.pin(VCC, true);
    TEST_ASSERT_TRUE(chip.vcc_on);
    elapse_us(10);
    TEST_ASSERT_EQUAL_UINT64(10, chip.powered_for(now_us()));
}

void test_socket_vcc_off_high_voltage(void) {
    Spy chip;
    chip.hv_pins = HV_A9;
    TestBoard b;
    attach(chip, ram28(), b);
    b.pin(VCC, false);
    b.hv(A9, true);
    TEST_ASSERT_TRUE(chip.has("vcc_off"));
}

/* M27C512.pdf p.8 2.8: the verify needs G at VIL. A read with a high voltage
 * on G/VPP gets a floating bus, and the model gets floating_read(). */
void test_socket_floating_read_reaches_the_model(void) {
    Eprom27 chip(m27c512());
    TestBoard b;
    attach(chip, m27c512().pinout, b);
    b.hv(OE, true);
    b.pin(OE, false);
    b.pin(CE, false);
    TEST_ASSERT_FALSE(chip.has("verify_g"));
    TEST_ASSERT_EQUAL_HEX8(0xFF, sample_data());
    TEST_ASSERT_TRUE(chip.has("verify_g"));
}

void test_socket_board_that_refuses_the_part(void) {
    Spy chip;
    TestBoard b;
    b.refuse = "no route";
    try {
        attach(chip, ram28(), b);
        TEST_FAIL_MESSAGE("attach() did not throw");
    } catch (const Unsupported& u) {
        TEST_ASSERT_EQUAL_STRING("no route", u.reason.c_str());
    }
}

/* A violation has the bus events before it, and each rule is recorded once. */
void test_socket_violation_has_the_last_cycles(void) {
    Spy chip;
    TestBoard b;
    attach(chip, ram28(), b);
    b.pin(OE, false);
    b.pin(CE, false);
    sample_data();
    chip.rule(now_us(), "key", "text %d", 1);
    chip.rule(now_us(), "key", "text %d", 2);
    TEST_ASSERT_EQUAL(1, chip.violations.size());
    TEST_ASSERT_EQUAL_STRING("text 1", chip.violations[0].rule.c_str());
    TEST_ASSERT_FALSE(chip.violations[0].cycles.empty());
    TEST_ASSERT_TRUE(chip.violations[0].cycles.back().find("-> 5Ah") != std::string::npos);
}

void test_pinout_tokens(void) {
    TEST_ASSERT_TRUE(has_token("OE/VPP", "VPP"));
    TEST_ASSERT_TRUE(has_token("OE/VPP", "OE"));
    TEST_ASSERT_FALSE(has_token("OE/VPP", "VP"));
    TEST_ASSERT_EQUAL_INT(9, address_bit("A9/VID"));
    TEST_ASSERT_EQUAL_INT(-1, address_bit("DQ1"));
    TEST_ASSERT_EQUAL_INT(-1, address_bit("A"));
}

void run_socket_tests(void) {
    RUN_TEST(test_socket_address_from_the_pinout);
    RUN_TEST(test_socket_read_gating);
    RUN_TEST(test_socket_ce_pulse);
    RUN_TEST(test_socket_ce_controlled_write);
    RUN_TEST(test_socket_we_controlled_write);
    RUN_TEST(test_socket_oe_low_stops_the_write);
    RUN_TEST(test_socket_bus_contention);
    RUN_TEST(test_socket_stray_high_voltage);
    RUN_TEST(test_socket_vcc_off);
    RUN_TEST(test_socket_vcc_off_high_voltage);
    RUN_TEST(test_socket_floating_read_reaches_the_model);
    RUN_TEST(test_socket_board_that_refuses_the_part);
    RUN_TEST(test_socket_violation_has_the_last_cycles);
    RUN_TEST(test_pinout_tokens);
}
