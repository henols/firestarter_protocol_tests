/* Self-tests over every baseline part: its pinout agrees with its spec, and
 * the power-up times of its datasheet are checked. */

#include <unity.h>

#include "../chips/eeprom28c_parts.h"
#include "../chips/eprom27_parts.h"
#include "../chips/intel28f_parts.h"
#include "../chips/nor_flash_parts.h"
#include "../chips/page_flash_parts.h"
#include "../chips/sram_parts.h"
#include "pinout27.h"
#include "selftest.h"

using namespace ds;

namespace {

/* A0 to the highest address bit and DQ0 to DQ7 once each, the control and
 * supply pins, and the VPP pin of the model. */
void check_pinout(const char* part, const Pinout& p, uint32_t size, const Chip& chip, bool write_pin) {
    const std::string name = std::string(part) + ": ";
    TEST_ASSERT_NOT_NULL_MESSAGE(p.cite, (name + "no pinout").c_str());
    TEST_ASSERT_EQUAL_MESSAGE(p.pins, p.pin.size(), (name + "one name for each pin").c_str());
    TEST_ASSERT_TRUE_MESSAGE(p.pins == 24 || p.pins == 28 || p.pins == 32, name.c_str());
    int bits = 0;
    while ((1ul << bits) < size) bits++;
    for (int a = 0; a < 24; a++) {
        int count = 0;
        for (const std::string& n : p.pin) count += address_bit(n) == a;
        TEST_ASSERT_EQUAL_MESSAGE(a < bits, count, (name + "A" + std::to_string(a)).c_str());
    }
    for (int d = 0; d < 8; d++) {
        int count = 0;
        for (const std::string& n : p.pin) count += numbered_token(n, "DQ") == d;
        TEST_ASSERT_EQUAL_MESSAGE(1, count, (name + "DQ" + std::to_string(d)).c_str());
    }
    for (const char* t : {"CE", "OE", "VCC", "GND"}) {
        TEST_ASSERT_NOT_EQUAL_MESSAGE(0, pin_with(p, t), (name + "no " + t).c_str());
    }
    TEST_ASSERT_EQUAL_MESSAGE(write_pin, pin_with(p, "WE") != 0, (name + "WE").c_str());
    TEST_ASSERT_EQUAL_MESSAGE(pin_with(p, "VPP"), chip.vpp_pin(p.pins), (name + "the VPP pin").c_str());
}

/* An access right after VCC rose. */
template <class Model, class Spec>
void check_power_up(const Spec& s, uint64_t read_us, uint64_t write_us) {
    if (read_us) {
        Model c(s);
        PinDriver d(c, false);
        d.ce(false); d.oe(false); d.we(false);
        c.vcc_switched(false, d.t);
        c.vcc_switched(true, d.t);
        d.oe(true); d.ce(true);
        d.read();
        TEST_ASSERT_TRUE_MESSAGE(c.has("tPUR"), s.part);
        Model late(s);
        PinDriver e(late, false);
        e.ce(false); e.oe(false); e.we(false);
        late.vcc_switched(false, e.t);
        late.vcc_switched(true, e.t);
        e.wait(read_us);
        e.oe(true); e.ce(true);
        e.read();
        TEST_ASSERT_FALSE_MESSAGE(late.has("tPUR"), s.part);
    }
    if (write_us) {
        for (const bool wait : {false, true}) {
            Model c(s);
            PinDriver d(c, false);
            d.ce(false); d.oe(false); d.we(false);
            c.vcc_switched(false, d.t);
            c.vcc_switched(true, d.t);
            if (wait) d.wait(write_us);
            d.write(0x5555 % s.size, 0xAA);
            TEST_ASSERT_EQUAL_MESSAGE(!wait, c.has("tPUW"), s.part);
        }
    }
}

}  // namespace

void test_parts_pinouts(void) {
    int parts = 0;
    for (const auto& p : kPageFlashParts) { check_pinout(p.name, p.spec().pinout, p.spec().size, PageFlash(p.spec()), true); parts++; }
    for (const auto& p : kNorParts) { check_pinout(p.name, p.spec().pinout, p.spec().size, NorFlash(p.spec()), true); parts++; }
    for (const auto& p : kEeprom28Parts) { check_pinout(p.name, p.spec().pinout, p.spec().size, Eeprom28(p.spec()), true); parts++; }
    for (const auto& p : kSramParts) { check_pinout(p.name, p.spec().pinout, p.spec().size, Sram(p.spec()), true); parts++; }
    for (const auto& p : kQuickPulseParts) { check_pinout(p.name, p.spec().pinout, p.spec().size, QuickPulse28F(p.spec()), true); parts++; }
    for (const auto& p : kStatusRegisterParts) { check_pinout(p.name, p.spec().pinout, p.spec().size, Wsm28F(p.spec()), true); parts++; }
    for (const auto& p : kEpromParts) {
        check_pinout(p.name, p.spec().pinout, p.spec().size, Eprom27(p.spec()), false);
        p27::assert_spec_pins({&p.spec()});
        parts++;
    }
    TEST_ASSERT_EQUAL_MESSAGE(37, parts, "every baseline part");
}

void test_parts_power_up_times(void) {
    for (const auto& p : kPageFlashParts) check_power_up<PageFlash>(p.spec(), p.spec().t_pur_us, p.spec().t_puw_us);
    for (const auto& p : kNorParts) check_power_up<NorFlash>(p.spec(), p.spec().t_pur_us, p.spec().t_puw_us);
    for (const auto& p : kEeprom28Parts) check_power_up<Eeprom28>(p.spec(), p.spec().t_pur_us, p.spec().t_puw_us);
}

/* Memory_Datasheets/01/HM6116.pdf p.5: the address is valid from tAS before the write to tWR after
 * it. */
void test_sram_address_change_in_write(void) {
    Sram c(hm6116());
    PinDriver d(c, false);
    d.ce(false); d.oe(false); d.we(false);
    d.address(0x10);
    d.data(0x55);
    d.ce(true);
    d.we(true);
    TEST_ASSERT_FALSE(c.has("address_change_in_write"));
    d.address(0x11);
    ASSERT_RULE(c, "address_change_in_write", "Memory_Datasheets/01/HM6116.pdf p.5");
}

/* Memory_Datasheets/23/M27C801.pdf: VCC 2 us (tVCHEL) before the program pulse. */
void test_m27c801_vcc_setup(void) {
    for (const uint64_t wait : {1, 2}) {
        Eprom27 c(m27c801());
        PinDriver d(c, true);
        d.ce(false); d.oe(false);
        d.data(0x00);
        d.wait(10);
        d.vcc(LOGIC_LOW);
        d.vcc(LOGIC_HIGH);
        d.vpp(HIGH_VOLTAGE);
        d.wait(wait);
        d.ce(true);
        d.wait(50);
        d.ce(false);
        TEST_ASSERT_EQUAL(wait < 2, c.has("tVCS"));
    }
}

/* t_BLC: after the byte-load window the write cycle runs, and the part takes no
 * byte. */
void test_page_flash_t_blc(void) {
    for (const auto& p : kPageFlashParts) {
        const PageFlashSpec& s = p.spec();
        if (s.shipped_with_sdp) continue; /* a plain write starts no load */
        PageFlash c(s);
        PinDriver d(c, false);
        d.ce(false); d.oe(false); d.we(false);
        d.write(0, 0x11);
        d.wait(s.t_blc_us + 1);
        d.write(1, 0x22);
        TEST_ASSERT_TRUE_MESSAGE(c.has("t_wc_write"), (std::string(s.part) + ": " + all_text(c)).c_str());
    }
}

void run_parts_tests(void) {
    RUN_TEST(test_parts_pinouts);
    RUN_TEST(test_parts_power_up_times);
    RUN_TEST(test_sram_address_change_in_write);
    RUN_TEST(test_m27c801_vcc_setup);
    RUN_TEST(test_page_flash_t_blc);
}
