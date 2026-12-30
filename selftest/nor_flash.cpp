/*
 * Self-tests of the NOR flash model (chips/nor_flash.h) with the
 * specs of nor_flash_parts.h. A pin driver (socket/pin_driver.h) plays each
 * waveform as the datasheet draws it.
 *
 * For each row of the feature matrix, a reference test does the function as
 * the datasheet shows: the model records no violation and gives the
 * documented result. For each rule(...) call of the model, a negative test
 * breaks that one rule: it fires, with its page.
 */

#include <unity.h>

#include <string.h>

#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "../chips/nor_flash_parts.h"
#include "../socket/pin_driver.h"
#include "selftest.h"

using namespace ds;

namespace {

struct Bench {
    /* /RESET (if the part has it) is held high. */
    explicit Bench(const NorSpec& spec) : s(spec), c(spec), d(c, false) {
        if (s.reset_pin) {
            d.dip(1ull << s.reset_pin);
        }
    }
    const NorSpec& s;
    NorFlash c;
    PinDriver d;

    /* One /CE-controlled write cycle, then 1 us. */
    void w(uint32_t a, uint8_t v) {
        d.write(a, v);
        d.wait(1);
    }
    void unlock() {
        w(s.unlock1, 0xAA);
        w(s.unlock2, 0x55);
    }
    void program(uint32_t a, uint8_t v) {
        unlock();
        w(s.unlock1, 0xA0);
        w(a, v);
    }
    void erase6(uint32_t a, uint8_t v) {
        unlock();
        w(s.unlock1, 0x80);
        unlock();
        w(a, v);
    }
    void chip_erase() { erase6(s.unlock1, 0x10); }
    void sector_erase(uint32_t a) { erase6(a, s.sector_erase_cmd ? s.sector_erase_cmd : 0x30); }
    void autoselect() {
        unlock();
        w(s.unlock1, 0x90);
    }
    void reset() { w(0, 0xF0); }
    /* The ID entry and the ID exit with the pause of the datasheet. */
    void id_entry() {
        autoselect();
        wait(s.id_pause_us);
    }
    void id_exit() {
        reset();
        wait(s.id_pause_us);
    }
    void reset_pin(bool high) { d.dip(high ? 1ull << s.reset_pin : 0); }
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
    void wait(uint64_t us) {
        d.wait(us);
        c.advance(d.t);
    }
    void fill(uint32_t from, uint32_t len, uint8_t v) { memset(c.mem.data() + from, v, len); }
};

}  // namespace

/* ------------------------------------------------------------ Am29F040B */

/* AM29F040B.pdf p.6 Table 1: Read with /CE and /OE low, /WE high. */
void test_am29f040b_read(void) {
    Bench b(am29f040b());
    b.c.mem[0x1234] = 0xA5;
    TEST_ASSERT_EQUAL_HEX8(0xA5, b.read(0x1234));
    b.d.ce(true);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.d.read(), "/OE high: outputs off");
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.9 and p.12 Table 4: AA/55/A0, then PA/PD; note 4: A18-A11
 * are don't care in the command cycles. p.13: DQ7 is the complement until
 * the program ends (p.25: 300 us max). */
void test_am29f040b_program(void) {
    Bench b(am29f040b());
    b.w(0x7F555, 0xAA);
    b.w(0x402AA, 0x55);
    b.w(0x00555, 0xA0);
    b.w(0x60100, 0x5A);
    TEST_ASSERT_TRUE(b.c.busy());
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x60100) & 0x80);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.read(0x60100));
    TEST_ASSERT_EQUAL_UINT32(1, b.c.programs_started);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.9 and p.15: a 0 to 1 program does not end, DQ5 goes to 1
 * past the limit. Table 4 note 6: the reset then returns to read mode. */
void test_am29f040b_zero_to_one_sets_dq5(void) {
    Bench b(am29f040b());
    b.c.mem[0x10] = 0x00;
    b.program(0x10, 0xFF);
    b.wait(b.s.program_max_us - 10);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x10) & 0x20);
    b.wait(20);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x20, b.read(0x10) & 0x20, "DQ5 = 1");
    b.reset();
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0x10), "p.9: the data is still 0");
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.10 and p.12 Table 4: the chip erase; DQ7 = 0 and DQ3 = 1
 * while it runs (p.13, p.15). */
void test_am29f040b_chip_erase(void) {
    Bench b(am29f040b());
    b.fill(0, b.s.size, 0x00);
    b.chip_erase();
    const uint8_t st = b.read(0x00000);
    TEST_ASSERT_EQUAL_HEX8(0x00, st & 0x80);
    TEST_ASSERT_EQUAL_HEX8(0x08, st & 0x08);
    b.wait(b.s.chip_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0x00000));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x7FFFF]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.chip_erases);
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.10: in the 50 us time-out more sector addresses can be
 * written; the time-out starts again (p.15). DQ3 is 0 in the window, 1
 * after it. */
void test_am29f040b_sector_erase_window_adds_sectors(void) {
    Bench b(am29f040b());
    b.fill(0, b.s.size, 0x00);
    b.sector_erase(0x10000);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0x10000) & 0x08, "DQ3 = 0 in the window");
    b.wait(30);
    b.w(0x30000, 0x30);
    b.wait(30);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0x30000) & 0x08, "the window started again");
    b.wait(b.s.erase_window_us);
    TEST_ASSERT_EQUAL_HEX8(0x08, b.read(0x30000) & 0x08);
    b.wait(b.s.sector_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x10000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x3FFFF]);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x20000]);
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.10: any command other than Sector Erase or Erase Suspend
 * in the time-out resets the part to read mode. */
void test_am29f040b_command_in_the_window_cancels_the_erase(void) {
    Bench b(am29f040b());
    b.fill(0x10000, 0x10000, 0x00);
    b.sector_erase(0x10000);
    b.reset();
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    b.wait(b.s.sector_erase_us + 100);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x10000));
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.11: B0 suspends the sector erase within 20 us. Then a read
 * in the erasing sector gives DQ7 = 1, DQ6 stops and DQ2 toggles (p.16 Table
 * 5); other sectors read and program; autoselect works and its reset goes
 * back to erase suspend; 30 resumes. */
void test_am29f040b_erase_suspend_and_resume(void) {
    Bench b(am29f040b());
    b.fill(0x10000, 0x10000, 0x00);
    b.sector_erase(0x10000);
    b.wait(b.s.erase_window_us + 10);
    b.w(0x0, 0xB0);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0x10000) & 0x80, "not yet suspended");
    b.wait(b.s.suspend_us);
    TEST_ASSERT_TRUE(b.c.erase_suspended());
    const uint8_t r1 = b.read(0x10000);
    const uint8_t r2 = b.read(0x10000);
    TEST_ASSERT_EQUAL_HEX8(0x80, r1 & 0x80);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(r1 & 0x40, r2 & 0x40, "DQ6 does not toggle");
    TEST_ASSERT_NOT_EQUAL_MESSAGE(r1 & 0x04, r2 & 0x04, "DQ2 toggles");
    b.c.mem[0x20000] = 0x77;
    TEST_ASSERT_EQUAL_HEX8(0x77, b.read(0x20000));
    b.program(0x20005, 0x12);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x80, b.read(0x20005) & 0x80, "p.13: DQ7 also in erase-suspend-program");
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x12, b.c.mem[0x20005]);
    b.autoselect();
    TEST_ASSERT_EQUAL_HEX8(0x01, b.read(0x00000));
    b.reset();
    TEST_ASSERT_TRUE_MESSAGE(b.c.erase_suspended(), "p.11: the part reverts to erase suspend");
    b.w(0x0, 0x30);
    TEST_ASSERT_TRUE(b.c.busy());
    b.wait(b.s.sector_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x10000]);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.11: Erase Suspend is ignored during the chip erase and the
 * program. */
void test_am29f040b_erase_suspend_ignored_in_a_chip_erase(void) {
    Bench b(am29f040b());
    b.chip_erase();
    b.w(0x0, 0xB0);
    b.wait(b.s.suspend_us + 1);
    TEST_ASSERT_FALSE(b.c.erase_suspended());
    TEST_ASSERT_TRUE(b.c.busy());
    b.wait(b.s.chip_erase_us);
    b.program(0x10, 0x00);
    b.w(0x0, 0xB0);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x10]);
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.14: DQ6 toggles with each read cycle under /OE or /CE.
 * /OE held low: no new read cycle, no toggle. */
void test_am29f040b_status_bits(void) {
    Bench b(am29f040b());
    b.program(0x100, 0x00);
    const uint8_t r1 = b.read(0x100);
    const uint8_t r2 = b.read(0x100);
    TEST_ASSERT_NOT_EQUAL(r1 & 0x40, r2 & 0x40);
    b.d.ce(true);
    b.d.oe(true);
    const uint8_t r3 = b.d.read();
    const uint8_t r4 = b.d.read();
    TEST_ASSERT_EQUAL(r3 & 0x40, r4 & 0x40);
    b.d.oe(false);
    b.d.ce(false);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, r1 & 0x04, "p.16 Table 5: DQ2 does not toggle in a program");
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.13 Figure 3 note 1 and p.23 Figure 12: DQ7 needs a valid
 * address (the program address); DQ6 does not. */
void test_am29f040b_status_at_another_address(void) {
    Bench b(am29f040b());
    b.program(0x100, 0x00);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x80, b.read(0x100) & 0x80, "VA: the complement");
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0x200) & 0x80, "not VA: DQ7 is not valid");
    TEST_ASSERT_NOT_EQUAL(b.read(0x200) & 0x40, b.read(0x200) & 0x40);
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.9: once the program begins, the part ignores the reset. */
void test_am29f040b_reset_is_ignored_during_a_program(void) {
    Bench b(am29f040b());
    b.program(0x10, 0x5A);
    b.reset();
    TEST_ASSERT_TRUE(b.c.busy());
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.c.mem[0x10]);
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.9 and p.12 notes 7-8: AA/55/90, then XX00 = 01, XX01 =
 * A4, SA X02 = 01 (protected) or 00. The reset exits. */
void test_am29f040b_software_autoselect(void) {
    Bench b(am29f040b());
    b.c.protected_sectors.insert(3);
    b.c.mem[0] = 0x33;
    b.autoselect();
    TEST_ASSERT_EQUAL_HEX8(0x01, b.read(0x00000));
    TEST_ASSERT_EQUAL_HEX8(0xA4, b.read(0x71201));
    TEST_ASSERT_EQUAL_HEX8(0x01, b.read(0x30002));
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x20002));
    b.reset();
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    TEST_ASSERT_EQUAL_HEX8(0x33, b.read(0x00000));
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.7 and p.8 Table 3: A9 at VID (11.5-12.5 V), A6 low, A1-A0
 * select the manufacturer, the device or the sector protect code. */
void test_am29f040b_hardware_autoselect(void) {
    Bench b(am29f040b());
    b.c.protected_sectors.insert(7);
    TEST_ASSERT_EQUAL_HEX8(HV_A9 | HV_OE, b.c.high_voltage_pins());
    b.d.a9(HIGH_VOLTAGE);
    TEST_ASSERT_EQUAL_HEX8(0x01, b.read(0x00000));
    TEST_ASSERT_EQUAL_HEX8(0xA4, b.read(0x00001));
    TEST_ASSERT_EQUAL_HEX8(0x01, b.read(0x70002));
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x00002));
    b.d.a9(LOGIC_LOW);
    ASSERT_CLEAN(b.c);
}

/* AM29F040B.pdf p.13: a program in a protected sector is busy about 2 us and
 * changes nothing. An erase of protected sectors only is busy about 100 us.
 * A chip erase skips the protected sectors. */
void test_am29f040b_protected_sectors(void) {
    Bench b(am29f040b());
    b.c.protected_sectors.insert(1);
    b.fill(0, b.s.size, 0x00);
    b.c.mem[0x10000] = 0xFF;
    b.program(0x10000, 0x00);
    TEST_ASSERT_TRUE(b.c.busy());
    b.wait(b.s.protected_program_us);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x10000]);
    b.sector_erase(0x10010);
    b.wait(b.s.erase_window_us + b.s.protected_erase_us);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x10010]);
    b.chip_erase();
    b.wait(b.s.chip_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x10010]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x20000]);
    ASSERT_CLEAN(b.c);
}

/* ----------------------------------------------------------- Am29F002BT */

/* AM29F002B.pdf p.10 Table 2: SA5 is 3A000h-3BFFFh. */
void test_am29f002bt_boot_sector_map(void) {
    Bench b(am29f002bt());
    b.fill(0, b.s.size, 0x00);
    TEST_ASSERT_EQUAL(6, b.c.sector_of(0x3C000));
    b.sector_erase(0x3A123);
    b.wait(b.s.erase_window_us + b.s.sector_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x3A000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x3BFFF]);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x39FFF]);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x3C000]);
    b.autoselect();
    TEST_ASSERT_EQUAL_HEX8(0xB0, b.read(0x00001));
    b.reset();
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------------ HY29F040A */

/* ----------------------------------------------------------- SST39SF040 */

/* SST39SF0x0A.pdf p.5 and p.8 Table 4-2 note 1: A14-A0 decoded; the program
 * ends within 20 us; p.6 3.6: DQ0-DQ6 are valid 1 us after DQ7. */
void test_sst39sf040_program(void) {
    Bench b(sst39sf040());
    b.w(0x45555, 0xAA);
    b.w(0x32AAA, 0x55);
    b.w(0x75555, 0xA0);
    b.w(0x7FF00, 0x5A);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x7FF00) & 0x80);
    b.wait(b.s.program_us);
    b.wait(b.s.outputs_settle_us);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.read(0x7FF00));
    ASSERT_CLEAN(b.c);
}

/* SST39SF0x0A.pdf p.5 and p.11: a 4 KB sector in TSE, no time-out window. */
void test_sst39sf040_sector_erase(void) {
    Bench b(sst39sf040());
    b.fill(0x7E000, 0x2000, 0x00);
    b.sector_erase(0x7F000);
    TEST_ASSERT_TRUE(b.c.busy());
    b.wait(b.s.sector_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x7F000]);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x7EFFF]);
    ASSERT_CLEAN(b.c);
}

/* SST39SF0x0A.pdf p.6 3.6-3.7: DQ7 is the complement in a program, 0 in an
 * erase; DQ6 toggles. The datasheet gives no valid-address rule. */
void test_sst39sf040_status_bits(void) {
    Bench b(sst39sf040());
    b.program(0x100, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0x200) & 0x80);
    b.wait(b.s.program_us);
    b.chip_erase();
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x300) & 0x80);
    TEST_ASSERT_NOT_EQUAL(b.read(0x300) & 0x40, b.read(0x300) & 0x40);
    b.wait(b.s.chip_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0x100));
    ASSERT_CLEAN(b.c);
}

/* SST39SF0x0A.pdf p.6-8: Software ID Entry AA/55/90, BF at 0, B7 at 1; exit
 * with F0 or AA/55/F0 (note 6: equivalent). */
void test_sst39sf040_software_id(void) {
    Bench b(sst39sf040());
    b.autoselect();
    TEST_ASSERT_EQUAL_HEX8(0xBF, b.read(0x00000));
    TEST_ASSERT_EQUAL_HEX8(0xB7, b.read(0x00001));
    b.reset();
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    b.autoselect();
    b.unlock();
    b.w(0x5555, 0xF0);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    ASSERT_CLEAN(b.c);
}

/* SST39SF0x0A.pdf p.8 Table 4-2: no Erase Suspend. p.9: A9 has no
 * high-voltage function. */
void test_sst39sf040_has_no_erase_suspend(void) {
    Bench b(sst39sf040());
    TEST_ASSERT_EQUAL_HEX8(0, b.c.high_voltage_pins());
    b.sector_erase(0x1000);
    b.w(0x0, 0xB0);
    b.wait(30);
    TEST_ASSERT_FALSE(b.c.erase_suspended());
    TEST_ASSERT_TRUE(b.c.busy());
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------- negative tests */

/* suspended_sector_program: a program in the suspended sector
 * (AM29F040B.pdf p.11). */
void test_nor_rule_suspended_sector_program(void) {
    Bench b(am29f040b());
    b.sector_erase(0x10000);
    b.w(0x0, 0xB0);
    b.program(0x10005, 0x12);
    ASSERT_ONLY_RULE(b.c, "suspended_sector_program", "AM29F040B.pdf p.10");
}

/* program_not_erased: a program of a byte that is not erased
 * (SST39SF0x0A.pdf p.5). */
void test_nor_rule_program_not_erased(void) {
    Bench b(sst39sf040());
    b.c.mem[0x10] = 0x0F;
    b.program(0x10, 0x05);
    ASSERT_ONLY_RULE(b.c, "program_not_erased", "SST39SF0x0A.pdf p.5");
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x05, b.c.mem[0x10]);
}

/* id_address: an SST ID read at address 2 (SST39SF0x0A.pdf p.8 note 5). */
void test_nor_rule_id_address_sst(void) {
    Bench b(sst39sf040());
    b.autoselect();
    b.read(0x00002);
    ASSERT_ONLY_RULE(b.c, "id_address", "SST39SF0x0A.pdf p.8");
}

/* id_address: an autoselect read at XX03 (AM29F040B.pdf p.9). */
void test_nor_rule_id_address_amd(void) {
    Bench b(am29f040b());
    b.autoselect();
    b.read(0x00003);
    ASSERT_ONLY_RULE(b.c, "id_address", "AM29F040B.pdf p.7-9");
}

/* hw_id_address: A9 at VID with A6 high (AM29F040B.pdf p.8 Table 3). */
void test_nor_rule_hw_id_address(void) {
    Bench b(am29f040b());
    b.d.a9(HIGH_VOLTAGE);
    b.read(0x00040);
    ASSERT_ONLY_RULE(b.c, "hw_id_address", "AM29F040B.pdf p.7");
}

/* ----------------------------------------- the parts of folders 12-17 */

/* Each reference helper plays one function of the feature matrix with the
 * values of the spec, and asserts the documented result with no rule broken.
 * NOR_PART_SELFTESTS makes the tests of one part. */

/* An address in the middle of the part, not in a boot block. */
static uint32_t mid_address(const NorSpec& s) {
    return s.size / 2 + 0x123;
}

/* Program AA/55/A0, PA/PD; DQ7 is the complement while it runs (program
 * section of the part); then the datum. */
static void ref_program(const NorSpec& s) {
    Bench b(s);
    const uint32_t a = mid_address(s);
    b.program(a, 0x5A);
    TEST_ASSERT_TRUE_MESSAGE(b.c.busy(), s.part);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x80, b.read(a) & 0x80, s.part);
    b.wait(b.s.program_us);
    b.wait(b.s.outputs_settle_us);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x5A, b.read(a), s.part);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.programs_started);
    TEST_ASSERT_TRUE_MESSAGE(b.c.in_read_mode(), s.part);
    ASSERT_CLEAN(b.c);
}

/* DQ6 toggles on each read cycle while the program runs. */
static void ref_toggle(const NorSpec& s) {
    Bench b(s);
    b.program(mid_address(s), 0x00);
    const uint8_t r1 = b.read(mid_address(s));
    const uint8_t r2 = b.read(mid_address(s));
    TEST_ASSERT_NOT_EQUAL_MESSAGE(r1 & 0x40, r2 & 0x40, s.part);
    ASSERT_CLEAN(b.c);
}

/* Chip erase AA/55/80/AA/55/10: every byte FF. */
static void ref_chip_erase(const NorSpec& s) {
    Bench b(s);
    b.fill(0, s.size, 0x00);
    b.chip_erase();
    TEST_ASSERT_TRUE_MESSAGE(b.c.busy(), s.part);
    b.wait(s.chip_erase_us);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.read(0), s.part);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.c.mem[s.size - 1], s.part);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.chip_erases);
    ASSERT_CLEAN(b.c);
}

/* Sector erase of sector `sec`: the sectors of its group (the sector alone
 * without erase_groups) are FF, the others keep their data. */
static void ref_sector_erase(const NorSpec& s, int sec) {
    Bench b(s);
    b.fill(0, s.size, 0x00);
    b.sector_erase(s.sector_starts[sec] + 0x10);
    b.wait(s.erase_window_us + s.sector_erase_us + 1);
    const uint32_t group = s.erase_groups ? s.erase_groups[sec] : 0;
    for (int i = 0; i < s.sector_count; i++) {
        const bool erased = s.erase_groups ? ((group >> i) & 1u) != 0 : i == sec;
        const uint32_t end = b.c.sector_end(i);
        char msg[96];
        snprintf(msg, sizeof(msg), "%s: sector %d of a sector erase of sector %d", s.part, i, sec);
        if (i < 64 || erased) {
            TEST_ASSERT_EQUAL_HEX8_MESSAGE(erased ? 0xFF : 0x00, b.c.mem[s.sector_starts[i]], msg);
            TEST_ASSERT_EQUAL_HEX8_MESSAGE(erased ? 0xFF : 0x00, b.c.mem[end - 1], msg);
        }
    }
    TEST_ASSERT_TRUE_MESSAGE(b.c.in_read_mode(), s.part);
    ASSERT_CLEAN(b.c);
}

/* Software ID: the entry, the codes, the exit (with the pauses of the
 * datasheet). */
static void ref_software_id(const NorSpec& s) {
    Bench b(s);
    b.c.mem[0] = 0x33;
    b.id_entry();
    if (s.ids) {
        for (int i = 0; i < s.id_count; i++) {
            TEST_ASSERT_EQUAL_HEX8_MESSAGE(s.ids[i].value, b.read(s.ids[i].address), s.part);
        }
    } else {
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(s.manufacturer_id, b.read(0), s.part);
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(s.device_id, b.read(1), s.part);
    }
    b.id_exit();
    TEST_ASSERT_TRUE_MESSAGE(b.c.in_read_mode(), s.part);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x33, b.read(0), s.part);
    ASSERT_CLEAN(b.c);
}

/* The lock query in ID mode: unlocked, then locked (fault injection). */
static void ref_lock_query(const NorSpec& s) {
    Bench b(s);
    uint32_t a = 0x02;
    uint8_t unlocked = 0x00, locked = 0x01;
    if (s.lock_query == NOR_LQ_BOOT) {
        a = s.lock_address;
        unlocked = s.lock_bits ? (uint8_t)~s.lock_bits : 0x00;
        locked = s.lock_bits ? 0xFF : 0x01;
    }
    b.id_entry();
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(unlocked, b.read(a), s.part);
    b.c.protected_sectors.insert(b.c.sector_of(a));
    b.c.chip_protected = s.lock_query == NOR_LQ_CHIP;
    b.c.boot_locked = s.lock_query == NOR_LQ_BOOT;
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(locked, b.read(a), s.part);
    b.id_exit();
    ASSERT_CLEAN(b.c);
}

/* Hardware ID: A9 at VID, the other address bits low. */
static void ref_hardware_id(const NorSpec& s) {
    Bench b(s);
    TEST_ASSERT_TRUE_MESSAGE((b.c.high_voltage_pins() & HV_A9) != 0, s.part);
    b.d.a9(HIGH_VOLTAGE);
    if (s.ids) {
        for (int i = 0; i < s.id_count; i++) {
            const uint32_t a = s.ids[i].address;
            if ((a & ~(0x3u | s.hw_id_select)) == 0) {
                TEST_ASSERT_EQUAL_HEX8_MESSAGE(s.ids[i].value, b.read(a), s.part);
            }
        }
    } else {
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(s.manufacturer_id, b.read(0), s.part);
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(s.device_id, b.read(1), s.part);
    }
    b.d.a9(LOGIC_LOW);
    ASSERT_CLEAN(b.c);
}

/* /RESET low stops a program, sets the outputs off; high again: read mode. */
static void ref_reset_pin(const NorSpec& s) {
    Bench b(s);
    const uint32_t a = mid_address(s);
    b.program(a, 0x00);
    TEST_ASSERT_TRUE(b.c.busy());
    b.reset_pin(false);
    TEST_ASSERT_FALSE_MESSAGE(b.c.busy(), "the operation stops");
    Pins read_pins = b.d.p;
    read_pins.ce_low = true;
    read_pins.oe_low = true;
    read_pins.oe = LOGIC_LOW;
    TEST_ASSERT_FALSE_MESSAGE(b.c.outputs_enabled(read_pins), "the outputs are off");
    b.reset_pin(true);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    ASSERT_CLEAN(b.c);
}

#define NOR_PART_SELFTESTS(name, SPEC, SEC)                                       \
    void test_##name##_program(void) { ref_program(SPEC); }                       \
    void test_##name##_toggle_bit(void) { ref_toggle(SPEC); }                     \
    void test_##name##_chip_erase(void) { ref_chip_erase(SPEC); }                 \
    void test_##name##_sector_erase(void) {                                       \
        if (!(SPEC).no_sector_erase) {                                            \
            ref_sector_erase(SPEC, SEC);                                          \
        }                                                                         \
    }                                                                             \
    void test_##name##_software_id(void) { ref_software_id(SPEC); }               \
    void test_##name##_lock_query(void) {                                         \
        if ((SPEC).lock_query != NOR_LQ_NONE) {                                   \
            ref_lock_query(SPEC);                                                 \
        }                                                                         \
    }                                                                             \
    void test_##name##_hardware_id(void) {                                        \
        if ((SPEC).has_vid) {                                                      \
            ref_hardware_id(SPEC);                                                \
        }                                                                         \
    }                                                                             \
    void test_##name##_reset_pin(void) {                                          \
        if ((SPEC).reset_pin) {                                                  \
            ref_reset_pin(SPEC);                                                  \
        }                                                                         \
    }

/* ------------------------------------------- negative tests of more rules */

/* AM29F002B.pdf p.10: with RESET# low the part "ignores all read/write
 * attempts" and the outputs are off. The program command does not reach
 * the part, a read gives no data, the model records no violation, and
 * RESET# high gives read mode with the cell as it was. */
void test_nor_reset_low_ignores_reads_and_writes(void) {
    Bench b(am29f002bt());
    const uint32_t a = 0x1234;
    b.c.mem[a] = 0xA5;
    b.reset_pin(false);
    b.program(a, 0x00);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(0, b.c.bus_writes, "the writes do not reach the part");
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xA5, b.c.mem[a], "the cell is not programmed");
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.read(a), "the outputs are off");
    b.reset_pin(true);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    TEST_ASSERT_EQUAL_HEX8(0xA5, b.read(a));
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------- fixes from the truth tables */

/* A9 and /OE at VID, /CE low and a /WE pulse of `us` at `a`. */
static void hv_we_pulse(Bench& b, uint32_t a, uint64_t us) {
    b.d.address(a);
    b.d.a9(HIGH_VOLTAGE);
    b.d.oe_hv(HIGH_VOLTAGE);
    b.d.ce(true);
    b.d.we(true);
    b.d.wait(us);
    b.d.we(false);
    b.d.ce(false);
    b.d.oe_hv(LOGIC_LOW);
}

/* HY29F040A.pdf p.4 Table 1 note 3 and Memory_Datasheets/16/MBM29F002.pdf
 * p.10 Table 2 note 3: /WE can be VIL in a read; /OE high then starts the
 * write. */
static void ref_read_with_we_low(const NorSpec& s) {
    Bench b(s);
    b.c.mem[0x1234] = 0xA5;
    b.d.address(0x1234);
    b.d.ce(true);
    b.d.oe(true);
    b.d.we(true);
    TEST_ASSERT_EQUAL_HEX8(0xA5, b.d.read());
    b.d.data(0xF0);
    b.d.oe(false);
    b.d.we(false);
    b.d.ce(false);
    b.d.release();
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(1, b.c.bus_writes, "/OE high starts the write");
    ASSERT_CLEAN(b.c);
}

/* The parts without the note: /WE low turns the outputs off. */
void test_am29f040b_read_with_we_low_is_off(void) {
    Bench b(am29f040b());
    b.c.mem[0x1234] = 0xA5;
    b.d.address(0x1234);
    b.d.ce(true);
    b.d.oe(true);
    b.d.we(true);
    TEST_ASSERT_FALSE(b.c.outputs_enabled(b.d.p));
}

/* ---------------------------------------------------------------- pinouts */

/* ------------------------------------------------------------ truth tables */

/* The code that an identifier row reads at `at`: NorSpec::truth_ids, the
 * values of the datasheet table. */
static uint8_t nor_truth_id(const NorSpec& s, uint32_t at) {
    for (const NorId& x : s.truth_ids) {
        if (x.address == at) {
            return x.value;
        }
    }
    char b[96];
    snprintf(b, sizeof(b), "%s: truth_ids has no code at 0x%05X", s.part, (unsigned)at);
    TEST_FAIL_MESSAGE(b);
    return 0;
}

/* The setup of a truth-table row (NorSpec::truth_setup), or nullptr. */
static const NorTruthSetup* nor_truth_setup(const NorSpec& s, const char* row) {
    for (const NorTruthSetup& x : s.truth_setup) {
        if (strcmp(x.row, row) == 0) {
            return &x;
        }
    }
    return nullptr;
}

/* Drives every row of the truth table of the part (NorSpec::truth). A row
 * runs at address 0, or at each address of NorSpec::truth_address. RESET#
 * is the aux pin on bus line reset_pin, high at rest. A Write row is a
 * write cycle that reaches the command interface (NorFlash::bus_writes); a
 * protect row is a protect or unprotect operation (NorFlash::protect_ops).
 * A row of NorSpec::truth_setup comes after its bus writes, in a table of
 * its own: the other rows start from read mode. */
static void check_nor_truth(const NorSpec& s) {
    TruthAdapter a;
    a.make = [&s] { return std::unique_ptr<Chip>(new NorFlash(s)); };
    if (s.reset_pin) {
        a.aux_pin = s.reset_pin;
        a.idle.aux = T::H;
    }
    /* The datasheet setup and hold times are in ns: 10 us is longer. The
     * row time is the protect (or unprotect) pulse width of the part. */
    a.step_us = 10;
    a.pulse_us = std::max<uint64_t>(1, std::max(s.protect_pulse_us, s.unprotect_pulse_us));
    a.data = 0x00;
    a.seed = [](Chip& c, uint32_t at, uint8_t v) {
        NorFlash& n = static_cast<NorFlash&>(c);
        n.mem[at % n.mem.size()] = v;
    };
    a.cell = [](Chip& c, uint32_t at) {
        NorFlash& n = static_cast<NorFlash&>(c);
        return n.mem[at % n.mem.size()];
    };
    /* The writes and protect operations before the row. */
    std::shared_ptr<uint32_t> before = std::make_shared<uint32_t>(0);
    a.did = [before](Chip& c) {
        NorFlash& n = static_cast<NorFlash&>(c);
        return n.bus_writes + n.protect_ops > *before;
    };
    a.before = [&s, before](Chip& c, PinDriver& d, const TruthRow& r) {
        NorFlash& n = static_cast<NorFlash&>(c);
        const NorTruthSetup* x = nor_truth_setup(s, r.name);
        if (x) {
            /* The command writes come after the power-up write time. */
            if (d.t < s.t_puw_us) {
                d.wait(s.t_puw_us - d.t);
            }
            for (const auto& w : x->writes) {
                d.write(w.first, w.second);
                d.wait(1);
            }
            d.release();
            d.wait(x->wait_us);
            n.advance(d.t);
        }
        *before = n.bus_writes + n.protect_ops;
    };
    a.id = [&s](uint32_t at) { return nor_truth_id(s, at); };

    auto names_a_row = [&s](const char* row, const char* field) {
        bool found = false;
        for (const TruthRow& r : s.truth.rows) {
            found = found || strcmp(r.name, row) == 0;
        }
        TEST_ASSERT_TRUE_MESSAGE(found, (std::string(s.part) + ": " + field + " names no row: " + row).c_str());
    };
    for (const NorTruthAddress& x : s.truth_address) {
        names_a_row(x.row, "truth_address");
    }
    for (const NorTruthSetup& x : s.truth_setup) {
        names_a_row(x.row, "truth_setup");
    }
    /* Key: the address, and the row name for a row with a setup. */
    std::map<std::pair<uint32_t, std::string>, TruthTable> groups;
    for (const TruthRow& r : s.truth.rows) {
        const std::string own = nor_truth_setup(s, r.name) ? r.name : "";
        bool listed = false;
        for (const NorTruthAddress& x : s.truth_address) {
            if (strcmp(r.name, x.row) == 0) {
                listed = true;
                groups[{x.address, own}].rows.push_back(r);
            }
        }
        if (!listed) {
            groups[{0, own}].rows.push_back(r);
        }
    }
    for (auto& g : groups) {
        g.second.cite = s.truth.cite;
        a.address = g.first.first;
        check_truth_table(g.second, a);
    }
}

#define NOR_TRUTH_TEST(name) \
    void test_##name##_truth_table(void) { check_nor_truth(name()); }
NOR_TRUTH_TEST(am29f040b)
NOR_TRUTH_TEST(am29f002bt)
NOR_TRUTH_TEST(sst39sf040)
NOR_TRUTH_TEST(sst39sf010a)

void run_nor_flash_tests(void) {
    RUN_TEST(test_am29f040b_read);
    RUN_TEST(test_am29f040b_program);
    RUN_TEST(test_am29f040b_zero_to_one_sets_dq5);
    RUN_TEST(test_am29f040b_chip_erase);
    RUN_TEST(test_am29f040b_sector_erase_window_adds_sectors);
    RUN_TEST(test_am29f040b_command_in_the_window_cancels_the_erase);
    RUN_TEST(test_am29f040b_erase_suspend_and_resume);
    RUN_TEST(test_am29f040b_erase_suspend_ignored_in_a_chip_erase);
    RUN_TEST(test_am29f040b_status_bits);
    RUN_TEST(test_am29f040b_status_at_another_address);
    RUN_TEST(test_am29f040b_reset_is_ignored_during_a_program);
    RUN_TEST(test_am29f040b_software_autoselect);
    RUN_TEST(test_am29f040b_hardware_autoselect);
    RUN_TEST(test_am29f040b_protected_sectors);
    RUN_TEST(test_am29f002bt_boot_sector_map);
    RUN_TEST(test_sst39sf040_program);
    RUN_TEST(test_sst39sf040_sector_erase);
    RUN_TEST(test_sst39sf040_status_bits);
    RUN_TEST(test_sst39sf040_software_id);
    RUN_TEST(test_sst39sf040_has_no_erase_suspend);
    RUN_TEST(test_nor_rule_suspended_sector_program);
    RUN_TEST(test_nor_rule_program_not_erased);
    RUN_TEST(test_nor_rule_id_address_sst);
    RUN_TEST(test_nor_rule_id_address_amd);
    RUN_TEST(test_nor_rule_hw_id_address);
    RUN_TEST(test_nor_reset_low_ignores_reads_and_writes);
    RUN_TEST(test_am29f040b_read_with_we_low_is_off);
    RUN_TEST(test_am29f040b_truth_table);
    RUN_TEST(test_am29f002bt_truth_table);
    RUN_TEST(test_sst39sf040_truth_table);
    RUN_TEST(test_sst39sf010a_truth_table);
}
