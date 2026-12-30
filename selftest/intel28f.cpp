/*
 * Self-tests of the 12 V Intel flash models (chips/intel28f.h)
 * with the specs of intel28f_parts.h. A pin driver (socket/pin_driver.h) plays
 * each waveform as the datasheet draws it.
 *
 * For each row of the feature matrix, a reference test does the function as
 * the datasheet shows: the model records no violation and gives the
 * documented result. For each rule(...) call of a model, a negative test
 * breaks that one rule: it fires, with its page.
 */

#include <unity.h>

#include <string.h>

#include "../chips/intel28f_parts.h"
#include "../socket/pin_driver.h"
#include "bench28f.h"
#include "selftest.h"

using namespace ds;

namespace {

struct Wsm : IntelBench<Wsm28F, Wsm28FSpec> {
    /* RP# (if the part has it) is held high. */
    explicit Wsm(const Wsm28FSpec& spec = p28f001bx_t()) : IntelBench(spec) {
        if (s.rp_pin >= 0) {
            d.dip(1ull << s.rp_pin);
        }
    }
    void program(uint32_t a, uint8_t v) {
        w(a, 0x40);
        w(a, v);
    }
    void erase(uint32_t a) {
        w(a, 0x20);
        w(a, 0xD0);
    }
    uint8_t status() {
        w(0, 0x70);
        return read(0);
    }
    void wait(uint64_t us) {
        d.wait(us);
        c.advance(d.t);
    }
};

struct Qp : IntelBench<QuickPulse28F, QuickPulse28FSpec> {
    explicit Qp(const QuickPulse28FSpec& spec = p28f010()) : IntelBench(spec) {}
    void program_pulse(uint32_t a, uint8_t v) {
        w(a, 0x40);
        w(a, v);
    }
    /* One loop of the program algorithm: the pulse, the program verify
     * command, tWHGL, the read. */
    uint8_t program_loop(uint32_t a, uint8_t v) {
        program_pulse(a, v);
        wait(s.t_whwh1_us);
        w(0, 0xC0);
        wait(s.t_whgl_us);
        return read(a);
    }
    /* One loop of the erase algorithm: the pulse, the erase verify command
     * at the byte, tWHGL, the read. */
    uint8_t erase_loop(uint32_t a) {
        w(0, 0x20);
        w(0, 0x20);
        wait(s.t_whwh2_us);
        w(a, 0xA0);
        wait(s.t_whgl_us);
        return read(a);
    }
};

const uint16_t kVpph = 12000;

}  // namespace

/* ----------------------------------------------------------- 28F001BX-T */

/* 28F001BX.pdf p.12 Table 2: read with CE# and OE# low. p.13: the status
 * register is 80H after power-up. */
void test_wsm_read_array(void) {
    Wsm b;
    b.c.mem[5] = 0x42;
    TEST_ASSERT_EQUAL_HEX8(0x42, b.read(5));
    TEST_ASSERT_EQUAL_HEX8(0x80, b.status());
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.14 Table 3 and p.17: 40H, then PA/PD; status output, SR.7 =
 * 0 until the program ends (p.31 tWHQV1 15 us). */
void test_wsm_program(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x100, 0x5A);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0) & 0x80);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    b.w(0, 0xFF);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.read(0x100));
    TEST_ASSERT_TRUE(b.c.in_read_array_mode());
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.15: the status register is latched at the fall of OE# or
 * CE#. OE# or CE# must go high before the next read updates it. */
void test_wsm_status_latch_needs_a_new_read_cycle(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x100, 0x00);
    b.d.release();
    b.d.ce(true);
    b.d.oe(true);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.d.read() & 0x80);
    b.d.wait(b.s.program_us + 5);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.d.read() & 0x80, "the latch holds the old status");
    b.d.oe(false);
    b.d.oe(true);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.d.read() & 0x80);
    b.d.oe(false);
    b.d.ce(false);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.15: 70H at any time; p.17: it is the one valid command
 * during a program. */
void test_wsm_read_status_during_a_program(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x10, 0x00);
    TEST_ASSERT_TRUE(b.c.busy());
    TEST_ASSERT_EQUAL_HEX8(0x00, b.status() & 0x80);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.15: one block per erase, BA in the block. p.11 Figure 6. */
void test_wsm_block_erase(void) {
    Wsm b;
    b.fill(0, b.s.size, 0x00);
    b.d.vpp(HIGH_VOLTAGE);
    b.erase(0x1C123);
    TEST_ASSERT_TRUE(b.c.busy());
    b.wait(b.s.parameter_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1C000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1CFFF]);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x1BFFF]);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x1D000]);
    TEST_ASSERT_EQUAL_UINT32(1, b.c.erases);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.15-16 and p.21 Figure 10: B0H; poll until SR.7 and SR.6
 * are 1; FFH and read another block; 70H; D0H resumes and clears SR.6. */
void test_wsm_erase_suspend_and_resume(void) {
    Wsm b;
    b.fill(0, b.s.size, 0x00);
    b.d.vpp(HIGH_VOLTAGE);
    b.erase(0x00000);
    b.wait(1000);
    b.w(0, 0xB0);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x00, b.read(0) & 0xC0, "not yet suspended");
    b.wait(b.s.suspend_us);
    TEST_ASSERT_EQUAL_HEX8(0xC0, b.read(0) & 0xC0);
    TEST_ASSERT_TRUE(b.c.erase_suspended());
    b.w(0, 0xFF);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0x1C000));
    TEST_ASSERT_EQUAL_HEX8(0xC0, b.status() & 0xC0);
    b.w(0, 0xD0);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(0) & 0xC0);
    b.wait(b.s.main_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x00000]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1BFFF]);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.15: 50H resets SR.5, SR.4 and SR.3. */
void test_wsm_clear_status(void) {
    Wsm b;
    b.program(0x10, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x88, b.read(0));
    b.w(0, 0x50);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.17: a program with VPP at VPPL sets SR.3. p.22: with SR.3
 * set the next program sets SR.4 and does nothing, until 50H. */
void test_wsm_vpp_low_sets_sr3(void) {
    Wsm b;
    b.d.vpp(LOGIC_LOW);
    b.program(0x10, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x88, b.read(0));
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x10, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x98, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x10]);
    b.w(0, 0x50);
    b.program(0x10, 0x00);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x10]);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.17: VPP drops to VPPL during the program: the WSM stops,
 * and SR.3 (Table 4: "Operation Abort") is 1. */
void test_wsm_vpp_drop_aborts_the_program(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x10, 0x00);
    b.d.vpp(LOGIC_LOW);
    TEST_ASSERT_FALSE(b.c.busy());
    TEST_ASSERT_EQUAL_HEX8(0x88, b.read(0));
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.17: "The internal WSM verify only detects errors for 1s
 * that do not successfully program to 0s". A 0 that the data asks to be 1
 * stays 0, and SR.4 stays 0. */
void test_wsm_zero_to_one_is_not_an_error(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.c.mem[0x10] = 0x0F;
    b.program(0x10, 0xF0);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x10]);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.18: a boot block program or erase with RP# at VIH sets the
 * program or erase status bit. */
void test_wsm_boot_block_is_locked(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.c.mem[0x1E000] = 0x00;
    b.program(0x1E001, 0x00);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x90, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1E001]);
    b.w(0, 0x50);
    b.erase(0x1E000);
    b.wait(b.s.boot_erase_us);
    TEST_ASSERT_EQUAL_HEX8(0xA0, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0x1E000]);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.12 note 8 and p.18: OE# at VHH from before the setup
 * until after the confirm unlocks the boot block. */
void test_wsm_boot_block_with_oe_at_vhh(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.d.oe_hv(HIGH_VOLTAGE);
    b.program(0x1E000, 0x12);
    b.d.oe_hv(LOGIC_LOW);
    b.wait(b.s.program_us);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0x12, b.c.mem[0x1E000]);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.13-14: 90H, 89H at 00000H and 94H at 00001H; it works with
 * VPP at VPPL. */
void test_wsm_identifier_command(void) {
    Wsm b;
    b.w(0, 0x90);
    TEST_ASSERT_EQUAL_HEX8(0x89, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0x94, b.read(1));
    b.w(0, 0xFF);
    TEST_ASSERT_TRUE(b.c.in_read_array_mode());
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.12 Table 2 and p.13 3.5.1: A9 at VID (p.25 11.5-13.0 V). */
void test_wsm_identifier_with_a9_at_vid(void) {
    Wsm b;
    TEST_ASSERT_EQUAL_HEX8(HV_A9 | HV_OE, b.c.high_voltage_pins());
    b.d.a9(HIGH_VOLTAGE);
    TEST_ASSERT_EQUAL_HEX8(0x89, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0x94, b.read(1));
    b.d.a9(LOGIC_LOW);
    ASSERT_CLEAN(b.c);
}

/* 28F001BX.pdf p.13: RP# low aborts the program and turns off the outputs;
 * after RP# goes high the part is in read array mode with status 80H. */
void test_wsm_deep_power_down(void) {
    Wsm b;
    const uint32_t rp_high = 1ull << b.s.rp_pin;
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x10, 0x00);
    b.d.dip(0);
    TEST_ASSERT_TRUE(b.c.deep_power_down());
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0xFF, b.read(0x10), "the outputs are off");
    b.w(0x20, 0x40);
    b.d.dip(rp_high);
    TEST_ASSERT_TRUE(b.c.in_read_array_mode());
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x10]);
    TEST_ASSERT_EQUAL_HEX8(0x80, b.status());
    ASSERT_CLEAN(b.c);
}

/* --------------------------------------------------------------- 28F010 */

/* 28F010.pdf p.6-8: with VPP at VPPL the part is read only, and command
 * writes have no effect. */
void test_qp_read_only_with_vpp_low(void) {
    Qp b;
    b.c.mem[3] = 0x77;
    b.program_pulse(3, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x77, b.read(3));
    b.w(0, 0x90);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0));
    ASSERT_CLEAN(b.c);
}

/* 28F010.pdf p.11 Figure 5: 40H, PA/PD, 10 us, C0H, 6 us, read, then 00H. */
void test_qp_quick_pulse_programming(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program_pulse(0x100, 0x5A);
    b.wait(b.s.t_whwh1_us);
    b.w(0, 0xC0);
    b.wait(b.s.t_whgl_us);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(0x5A, b.read(0x3FF), "p.10: no new address is latched");
    b.w(0, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.read(0x100));
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    ASSERT_CLEAN(b.c);
}

/* 28F010.pdf p.12 Figure 6: every byte 00H, 20H 20H, 10 ms, A0H at the
 * byte, 6 us, read FFH, then 00H. */
void test_qp_quick_erase(void) {
    Qp b;
    b.fill(0, b.s.size, 0x00);
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x20);
    b.w(0, 0x20);
    b.wait(10000);
    b.w(0x123, 0xA0);
    b.wait(b.s.t_whgl_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0));
    b.w(0, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x1FFFF]);
    ASSERT_CLEAN(b.c);
}

/* 28F010.pdf p.10: a setup command and two FFH writes abort the operation,
 * and the memory does not change. */
void test_qp_reset_aborts_the_setup(void) {
    Qp b;
    b.c.mem[5] = 0x00;
    b.d.vpp(HIGH_VOLTAGE);
    b.w(5, 0x40);
    b.w(5, 0xFF);
    b.w(5, 0xFF);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    b.w(0, 0x20);
    b.w(0, 0xFF);
    b.w(0, 0xFF);
    TEST_ASSERT_TRUE(b.c.in_read_mode());
    b.w(0, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x00, b.read(5));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[6]);
    ASSERT_CLEAN(b.c);
}

/* 28F010.pdf p.8-9: 90H with VPP at VPPH; 89H at 0000H, B4H at 0001H. */
void test_qp_identifier_command(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x90);
    TEST_ASSERT_EQUAL_HEX8(0x89, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xB4, b.read(1));
    b.w(0, 0x00);
    ASSERT_CLEAN(b.c);
}

/* 28F010.pdf p.7 Table 2 and p.8: A9 at VID (p.15 11.5-13.0 V). */
void test_qp_identifier_with_a9_at_vid(void) {
    Qp b;
    TEST_ASSERT_EQUAL_HEX8(HV_A9, b.c.high_voltage_pins());
    b.d.a9(HIGH_VOLTAGE);
    TEST_ASSERT_EQUAL_HEX8(0x89, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xB4, b.read(1));
    b.d.a9(LOGIC_LOW);
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------ negative tests */

/* FFH during the program (28F001BX.pdf p.14, p.17). */
void test_wsm_rule_command_while_busy(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program(0x10, 0x00);
    b.w(0, 0xFF);
    ASSERT_ONLY_RULE(b.c, "command_while_busy", "28F001BX.pdf p.14-17");
    TEST_ASSERT_FALSE_MESSAGE(b.c.in_read_array_mode(), "FFH is not recognized");
}

/* 40H in erase suspend (28F001BX.pdf p.16). */
void test_wsm_rule_command_in_suspend(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.erase(0);
    b.w(0, 0xB0);
    b.wait(b.s.suspend_us);
    b.w(0x1C000, 0x40);
    ASSERT_ONLY_RULE(b.c, "command_in_suspend", "28F001BX.pdf p.16");
}

/* 20H, then FFH (28F001BX.pdf p.17): SR.5 and SR.4 are 1. */
void test_wsm_rule_command_sequence(void) {
    Wsm b;
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x20);
    b.w(0, 0xFF);
    ASSERT_ONLY_RULE(b.c, "command_sequence", "28F001BX.pdf p.17");
    TEST_ASSERT_EQUAL_HEX8(0xB0, b.read(0));
}

void test_wsm_rule_reserved_command(void) {
    Wsm b;
    b.w(0, 0x10);
    ASSERT_ONLY_RULE(b.c, "reserved_command", "28F001BX.pdf p.14 Table 3");
}

/* A9 at VID with A1 high (28F001BX.pdf p.12 Table 2 note 4). */
void test_wsm_rule_hw_id_address(void) {
    Wsm b;
    b.d.a9(HIGH_VOLTAGE);
    b.read(2);
    ASSERT_ONLY_RULE(b.c, "hw_id_address", "28F001BX.pdf p.12 Table 2");
}

/* 00H in place of C0H after the program (28F010.pdf p.11 Figure 5). */
void test_qp_rule_operation_end(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program_pulse(0x10, 0x00);
    b.wait(b.s.t_whwh1_us);
    b.w(0, 0x00);
    ASSERT_ONLY_RULE(b.c, "operation_end", "28F010.pdf p.11 Figure 5");
}

/* C0H 2 us after the data write (28F010.pdf p.23). */
void test_qp_rule_t_whwh1(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program_pulse(0x10, 0x00);
    b.w(0, 0xC0);
    ASSERT_ONLY_RULE(b.c, "t_whwh1", "28F010.pdf p.23");
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x10]);
}

/* A verify read 2 us after C0H (28F010.pdf p.23). */
void test_qp_rule_t_whgl(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program_pulse(0x10, 0x00);
    b.wait(b.s.t_whwh1_us);
    b.w(0, 0xC0);
    b.read(0);
    ASSERT_ONLY_RULE(b.c, "t_whgl", "28F010.pdf p.23");
}

/* A read before the verify command (28F010.pdf p.11 Figure 5). */
void test_qp_rule_read_during_operation(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.program_pulse(0x10, 0x00);
    b.read(0x10);
    ASSERT_ONLY_RULE(b.c, "read_during_operation", "28F010.pdf p.11 Figure 5");
}

/* An erase of bytes that are not 00H (28F010.pdf p.10, p.12 Figure 6). */
void test_qp_rule_erase_not_zeroed(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x20);
    b.w(0, 0x20);
    ASSERT_ONLY_RULE(b.c, "erase_not_zeroed", "28F010.pdf p.10");
}

/* 20H, then D0H (28F010.pdf p.8 Table 3). */
void test_qp_rule_erase_setup(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x20);
    b.w(0, 0xD0);
    ASSERT_ONLY_RULE(b.c, "erase_setup", "28F010.pdf p.8 Table 3");
}

/* A0H 100 us after the erase command (28F010.pdf p.23). */
void test_qp_rule_t_whwh2(void) {
    Qp b;
    b.fill(0, b.s.size, 0x00);
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x20);
    b.w(0, 0x20);
    b.wait(100);
    b.w(0, 0xA0);
    ASSERT_ONLY_RULE(b.c, "t_whwh2", "28F010.pdf p.23");
    TEST_ASSERT_EQUAL_HEX8(0x00, b.c.mem[0]);
}

void test_qp_rule_reserved_command(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x50);
    ASSERT_ONLY_RULE(b.c, "reserved_command", "28F010.pdf p.8 Table 3");
}

/* A9 at VID with A4 high (28F010.pdf p.7 Table 2 note 2). */
void test_qp_rule_hw_id_address(void) {
    Qp b;
    b.d.a9(HIGH_VOLTAGE);
    b.read(0x10);
    ASSERT_ONLY_RULE(b.c, "hw_id_address", "28F010.pdf p.7 Table 2");
}

/* ------------------------------------------------ 28F010-kind parts */

/* The reference of a 28F010-kind part, as its datasheet draws it: the
 * identifier command (90H), the program algorithm on one byte, the 00H
 * program of every byte, and the erase algorithm. */
static void qp_reference(const QuickPulse28FSpec& spec) {
    Qp b(spec);
    b.d.vpp(HIGH_VOLTAGE);
    b.wait(spec.t_vpel_us);
    b.w(0, spec.id_command ? spec.id_command : 0x90);
    TEST_ASSERT_EQUAL_HEX8(spec.manufacturer_id, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(spec.device_id, b.read(1));
    b.w(0, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.program_loop(0x100, 0x5A));
    b.fill(0, spec.size, 0x00); /* the 00H program of every byte */
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.erase_loop(0));
    b.w(0, 0x00);
    b.d.vpp(LOGIC_LOW);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(spec.size - 1));
    ASSERT_CLEAN(b.c);
    /* The command register takes a write only with VPP at VPPH. */
    Qp v(spec);
    v.d.vpp(LOGIC_LOW);
    v.w(0, 0x90);
    TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)v.c.command_writes);
}

/* 28F010.pdf p.11 Figure 5: up to 25 pulses on one byte. */
void test_qp_25_program_pulses(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    for (int i = 0; i < 25; i++) {
        b.program_loop(0x10, 0x00);
    }
    b.program_loop(0x11, 0x00); /* the count starts again at the next byte */
    ASSERT_CLEAN(b.c);
}

/* 28F010.pdf p.12 Figure 6: up to 1000 erase pulses. The test gives the
 * bytes 00H again before each pulse, as a part that does not erase. */
static void erase_pulses(Qp& b, int n) {
    for (int i = 0; i < n; i++) {
        b.fill(0, b.s.size, 0x00);
        b.erase_loop(0);
    }
}

void test_qp_1000_erase_pulses(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    erase_pulses(b, 1000);
    ASSERT_CLEAN(b.c);
}

/* -------------------------------------------------------- CAT28F001P */

/* ----------------------------------------- negative tests, more rules */

/* A 26th pulse on one byte (28F010.pdf p.11 Figure 5). */
void test_qp_rule_program_pulses(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    for (int i = 0; i < 26; i++) {
        b.program_loop(0x10, 0x00);
    }
    ASSERT_ONLY_RULE(b.c, "program_pulses", "28F010.pdf p.11 Figure 5");
}

/* A 1001st erase pulse (28F010.pdf p.12 Figure 6). */
void test_qp_rule_erase_pulses(void) {
    Qp b;
    b.d.vpp(HIGH_VOLTAGE);
    erase_pulses(b, 1001);
    ASSERT_ONLY_RULE(b.c, "erase_pulses", "28F010.pdf p.10, p.12 Figure 6");
}

/* ------------------------------------------------------------- MX26C2000B */

#define MX2_PAGE "Memory_Datasheets/25/MX26C2000B.pdf"

/* p.3, p.7, p.8: 90H, the program algorithm on one byte, and the erase with
 * no 00H program first, whose verify starts at 0000H. */
void test_qp_mx26c2000b_algorithms(void) {
    Qp b(mx26c2000b());
    b.d.vpp(HIGH_VOLTAGE);
    b.wait(b.s.t_vpel_us);
    b.w(0, 0x90);
    TEST_ASSERT_EQUAL_HEX8(0xC2, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xC3, b.read(1));
    b.w(0, 0x00);
    TEST_ASSERT_EQUAL_HEX8(0x5A, b.program_loop(0x100, 0x5A));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.erase_loop(0));
    b.w(0, 0x00);
    b.d.vpp(LOGIC_HIGH);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0x100));
    ASSERT_CLEAN(b.c);
}

/* p.8: after a failed byte the next pulse, then the verify again at that
 * byte. */
void test_qp_mx26c2000b_erase_verify_resumes(void) {
    Qp b(mx26c2000b());
    b.d.vpp(HIGH_VOLTAGE);
    b.wait(b.s.t_vpel_us);
    b.fill(0, b.s.size, 0x00);
    b.w(0, 0x20);
    b.w(0, 0x20);
    b.wait(b.s.t_whwh2_us);
    b.w(0x10, 0xA0);
    b.wait(b.s.t_whgl_us);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.read(0x10));
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.erase_loop(0x11));
    ASSERT_CLEAN(b.c);
}

/* p.3, p.6, p.8: at most 30 erase pulses. */
void test_qp_mx26c2000b_31_erase_pulses(void) {
    Qp b(mx26c2000b());
    b.d.vpp(HIGH_VOLTAGE);
    b.wait(b.s.t_vpel_us);
    for (int i = 0; i < 30; i++) {
        b.erase_loop(0);
    }
    TEST_ASSERT_FALSE(b.c.has("erase_pulses"));
    b.erase_loop(0);
    ASSERT_ONLY_RULE(b.c, "erase_pulses", MX2_PAGE " p.3, p.6, p.8");
}

/* p.4, p.5: the command register takes a write only with VPP at VPPH. */
void test_qp_mx26c2000b_write_with_vpp_low(void) {
    Qp b(mx26c2000b());
    b.d.vpp(LOGIC_HIGH);
    b.w(0, 0x40);
    b.w(0x100, 0x00);
    TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)b.c.command_writes);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.c.mem[0x100]);
}

/* p.12 tVPEL 1 us. */
void test_qp_mx26c2000b_ce_low_right_after_vpp(void) {
    Qp b(mx26c2000b());
    b.d.vpp(HIGH_VOLTAGE);
    b.w(0, 0x00);
    ASSERT_ONLY_RULE(b.c, "tVPEL", MX2_PAGE " p.12");
}

/* p.11, p.12 tVCS 50 us. */
void test_qp_mx26c2000b_ce_low_right_after_vcc(void) {
    Qp b(mx26c2000b());
    b.d.vcc(LOGIC_LOW);
    b.d.vcc(LOGIC_HIGH);
    b.wait(10);
    b.read(0);
    ASSERT_ONLY_RULE(b.c, "tVCS", MX2_PAGE " p.12");
}

/* p.5 Table 1: the identifier with A9 at VID is a READ-ONLY row (VPP at
 * VPPL). */
void test_qp_mx26c2000b_identifier_with_vpp_high(void) {
    Qp b(mx26c2000b());
    b.d.vpp(HIGH_VOLTAGE);
    b.d.a9(HIGH_VOLTAGE);
    b.wait(b.s.t_vpel_us);
    TEST_ASSERT_EQUAL_HEX8(0xC3, b.read(1));
    ASSERT_ONLY_RULE(b.c, "id_vpp_high", MX2_PAGE " p.5, p.11");
}

void test_qp_mx26c2000b_identifier_with_a9_at_vid(void) {
    Qp b(mx26c2000b());
    b.d.a9(HIGH_VOLTAGE);
    TEST_ASSERT_EQUAL_HEX8(0xC2, b.read(0));
    TEST_ASSERT_EQUAL_HEX8(0xC3, b.read(1));
    b.d.a9(LOGIC_LOW);
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------- truth tables */

/* AUX is RP# (the bus line of the RP pin of the pinout). */
void wsm_truth_table(const Wsm28FSpec& spec, uint8_t mfr, uint8_t dev) {
    TruthAdapter a = flash_truth<Wsm28F>(spec, mfr, dev);
    a.aux_pin = spec.rp_pin;
    a.idle.aux = T::H; /* RP# at VIH */
    check_truth_table(spec.truth, a);
}

/* 28F001BX.pdf p.12 Table 2: 89H, 94H (-T). */
void test_28f001bx_t_truth_table(void) {
    wsm_truth_table(p28f001bx_t(), 0x89, 0x94);
}

void qp_truth_table(const QuickPulse28FSpec& spec, uint8_t mfr, uint8_t dev) {
    check_truth_table(spec.truth, flash_truth<QuickPulse28F>(spec, mfr, dev));
}

/* 28F010.pdf p.7 Table 2: 89H, B4H. */
void test_28f010_truth_table(void) {
    qp_truth_table(p28f010(), 0x89, 0xB4);
}

/* Memory_Datasheets/25/MX26C2000B.pdf p.5 Table 1: C2H, C3H. */
void test_mx26c2000b_truth_table(void) {
    qp_truth_table(mx26c2000b(), 0xC2, 0xC3);
}

/* 28F010.pdf p.7 Table 2: the Read row has WE# at VIH, also at VPPL. With
 * WE# low the outputs are off. */
void test_qp_read_needs_we_high(void) {
    Qp b;
    b.c.mem[0x123] = 0x3C;
    b.d.address(0x123);
    b.d.we(true);
    b.d.oe(true);
    b.d.ce(true);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b.d.read());
    b.d.ce(false);
    b.d.oe(false);
    b.d.we(false);
    ASSERT_CLEAN(b.c);
}

/* ------------------------------------------------------- DIP pinouts */

/* The pinout of each 28F010-kind spec: VPP on the VPP pin of the model, and
 * no RP# pin. Memory_Datasheets/37/M28F201.pdf and Memory_Datasheets/37/M5M28F101AFP.pdf have no DIP drawing. */
void test_qp_pinouts_agree_with_the_specs(void) {
    const QuickPulse28FSpec* specs[] = {&p28f010(), &mx26c2000b()};
    for (const QuickPulse28FSpec* s : specs) {
        assert_pinout_agrees<QuickPulse28F>(*s);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(0, pin_with(s->pinout, "RP"), s->part);
    }
    const QuickPulse28FSpec* no_dip[] = {};
    for (const QuickPulse28FSpec* s : no_dip) {
        TEST_ASSERT_NULL_MESSAGE(s->pinout.cite, s->part);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(0, s->pinout.pins, s->part);
        TEST_ASSERT_TRUE_MESSAGE(s->pinout.pin.empty(), s->part);
    }
}

void run_intel28f_tests(void) {
    RUN_TEST(test_wsm_read_array);
    RUN_TEST(test_wsm_program);
    RUN_TEST(test_wsm_status_latch_needs_a_new_read_cycle);
    RUN_TEST(test_wsm_read_status_during_a_program);
    RUN_TEST(test_wsm_block_erase);
    RUN_TEST(test_wsm_erase_suspend_and_resume);
    RUN_TEST(test_wsm_clear_status);
    RUN_TEST(test_wsm_vpp_low_sets_sr3);
    RUN_TEST(test_wsm_vpp_drop_aborts_the_program);
    RUN_TEST(test_wsm_zero_to_one_is_not_an_error);
    RUN_TEST(test_wsm_boot_block_is_locked);
    RUN_TEST(test_wsm_boot_block_with_oe_at_vhh);
    RUN_TEST(test_wsm_identifier_command);
    RUN_TEST(test_wsm_identifier_with_a9_at_vid);
    RUN_TEST(test_wsm_deep_power_down);
    RUN_TEST(test_qp_read_only_with_vpp_low);
    RUN_TEST(test_qp_quick_pulse_programming);
    RUN_TEST(test_qp_quick_erase);
    RUN_TEST(test_qp_reset_aborts_the_setup);
    RUN_TEST(test_qp_identifier_command);
    RUN_TEST(test_qp_identifier_with_a9_at_vid);
    RUN_TEST(test_wsm_rule_command_while_busy);
    RUN_TEST(test_wsm_rule_command_in_suspend);
    RUN_TEST(test_wsm_rule_command_sequence);
    RUN_TEST(test_wsm_rule_reserved_command);
    RUN_TEST(test_wsm_rule_hw_id_address);
    RUN_TEST(test_qp_rule_operation_end);
    RUN_TEST(test_qp_rule_t_whwh1);
    RUN_TEST(test_qp_rule_t_whgl);
    RUN_TEST(test_qp_rule_read_during_operation);
    RUN_TEST(test_qp_rule_erase_not_zeroed);
    RUN_TEST(test_qp_rule_erase_setup);
    RUN_TEST(test_qp_rule_t_whwh2);
    RUN_TEST(test_qp_rule_reserved_command);
    RUN_TEST(test_qp_rule_hw_id_address);
    RUN_TEST(test_qp_25_program_pulses);
    RUN_TEST(test_qp_1000_erase_pulses);
    RUN_TEST(test_qp_rule_program_pulses);
    RUN_TEST(test_qp_rule_erase_pulses);
    RUN_TEST(test_qp_mx26c2000b_algorithms);
    RUN_TEST(test_qp_mx26c2000b_erase_verify_resumes);
    RUN_TEST(test_qp_mx26c2000b_31_erase_pulses);
    RUN_TEST(test_qp_mx26c2000b_write_with_vpp_low);
    RUN_TEST(test_qp_mx26c2000b_ce_low_right_after_vpp);
    RUN_TEST(test_qp_mx26c2000b_ce_low_right_after_vcc);
    RUN_TEST(test_qp_mx26c2000b_identifier_with_vpp_high);
    RUN_TEST(test_qp_mx26c2000b_identifier_with_a9_at_vid);
    RUN_TEST(test_28f001bx_t_truth_table);
    RUN_TEST(test_28f010_truth_table);
    RUN_TEST(test_mx26c2000b_truth_table);
    RUN_TEST(test_qp_read_needs_we_high);
    RUN_TEST(test_qp_pinouts_agree_with_the_specs);
}
