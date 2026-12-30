/*
 * 12 V flash with a command register. Two kinds of part: with
 * no status register (Quick-Pulse Programming, Quick Erase), and with a status
 * register and a boot block.
 */

#include "../chips/intel28f_parts.h"
#include "../harness/operations.h"

namespace ds {
namespace {

template <class Part, class Spec>
Target target(const Part& p, const Spec& spec) {
    return target_of(p.name, spec);
}

/* ---- No status register -------------------------------------------------- */

void qp_read(const QuickPulsePart& p) {
    QuickPulse28F chip(p.spec());
    check_read(chip, target(p, p.spec()), read_cite(p.spec()));
}

void qp_write(const QuickPulsePart& p) {
    QuickPulse28F chip(p.spec());
    check_write(chip, target(p, p.spec()), 0x100, 16, Expect().source(p.spec().cite_program));
}

void qp_erase(const QuickPulsePart& p) {
    QuickPulse28F chip(p.spec());
    check_erase(chip, target(p, p.spec()), 0x5A, Expect().source(p.spec().cite_erase));
}

/* The 90H command needs VPP high. The first two array bytes are 00H, so they
 * do not match the ID. */
void qp_id(const QuickPulsePart& p, uint16_t id, bool good) {
    QuickPulse28F chip(p.spec());
    chip.mem[0] = chip.mem[1] = 0x00;
    Expect e;
    e.source(std::string(p.spec().cite_id) + ": with VPP low the 90H command is not decoded");
    check_chip_id(chip, target(p, p.spec()), id, good ? e : e.fails());
}

void qp_chip_id(const QuickPulsePart& p) { qp_id(p, p.chip_id, true); }
void qp_wrong_id(const QuickPulsePart& p) { qp_id(p, p.chip_id ^ 0x0001, false); }

/* ---- Status register and boot block -------------------------------------- */

void sr_read(const StatusRegisterPart& p) {
    Wsm28F chip(p.spec());
    check_read(chip, target(p, p.spec()), read_cite(p.spec()));
}

/* The program command, the data, the status register, then the read array
 * mode. */
void sr_write(const StatusRegisterPart& p) {
    Wsm28F chip(p.spec());
    const Outcome out = check_write(chip, target(p, p.spec()), 0x100, 256, Expect().source(p.cite_write));
    if (!out.failed) {
        expect_that(chip.in_read_array_mode(), "read_array", p.cite_write,
                    "the part is in the read array mode at the end", "it is in another mode");
    }
}

/* The status register reports VPP low: the part aborted the operation. */
void sr_write_vpp_low(const StatusRegisterPart& p) {
    Wsm28F chip(p.spec());
    chip.vpp_pin_open = true;
    check_write(chip, target(p, p.spec()), 0, 4, Expect().fails().source(p.cite_vpp_low));
}

void expect_program(const Wsm28F& chip, const char* cite) {
    expect_that(chip.programs >= 1, "program_reached", cite, "a program command reaches the part", "none reached it");
}

/* The status register reports a byte program error. */
void sr_write_program_error(const StatusRegisterPart& p) {
    Wsm28F chip(p.spec());
    chip.failing_addresses.insert(2);
    check_write(chip, target(p, p.spec()), 0, 8, Expect().fails().source(p.cite_program_error));
    expect_program(chip, p.cite_program_error);
}

/* A write in the boot block needs two high voltages at the same time. With one
 * rail, the part refuses the program and the write must fail. */
void sr_write_boot_block(const StatusRegisterPart& p) {
    Wsm28F chip(p.spec());
    check_write(chip, target(p, p.spec()), p.boot_block, 16, Expect().fails().source(p.cite_boot_write));
    expect_program(chip, p.cite_boot_write);
}

/* The part has no chip erase. A reported success must leave every byte FFH. */
void sr_erase(const StatusRegisterPart& p) {
    Wsm28F chip(p.spec());
    check_erase(chip, target(p, p.spec()), 0x00, Expect().any().source(p.cite_erase));
}

/* A part that erases within the maximum of the datasheet is a good part. */
void sr_slow_block_erase(const StatusRegisterPart& p) {
    Wsm28FSpec slow = p.spec();
    slow.main_erase_us = p.block_erase_max_us;
    Wsm28F chip(slow);
    const Outcome out =
        check_erase(chip, target(p, slow), 0x00, Expect().no_data().source(p.cite_block_erase_max));
    if (!out.failed) {
        expect_byte(chip.mem, 0, 0xFF, p.cite_block_erase_max, "the block is erased");
    }
}

void sr_id(const StatusRegisterPart& p, uint16_t id, bool good) {
    Wsm28F chip(p.spec());
    Expect e;
    e.source(p.spec().cite_id);
    check_chip_id(chip, target(p, p.spec()), id, good ? e : e.fails());
}

void sr_chip_id(const StatusRegisterPart& p) { sr_id(p, p.chip_id, true); }
void sr_wrong_id(const StatusRegisterPart& p) { sr_id(p, p.chip_id ^ 0x0001, false); }

template <class Part>
void add(const Part& p, Operation op, const char* name, void (*test)(const Part&)) {
    add_test(op, p.name, name, [&p, test]() { test(p); });
}

}  // namespace

void add_intel_flash_tests() {
    for (const QuickPulsePart& p : kQuickPulseParts) {
        add(p, OP_READ, "read", qp_read);
        add(p, OP_WRITE, "quick_pulse", qp_write);
        add(p, OP_ERASE, "quick_erase", qp_erase);
        add(p, OP_CHIP_ID, "chip_id", qp_chip_id);
        add(p, OP_CHIP_ID, "wrong_id", qp_wrong_id);
    }
    for (const StatusRegisterPart& p : kStatusRegisterParts) {
        add(p, OP_READ, "read", sr_read);
        add(p, OP_WRITE, "write", sr_write);
        add(p, OP_WRITE, "vpp_low", sr_write_vpp_low);
        add(p, OP_WRITE, "program_error", sr_write_program_error);
        add(p, OP_WRITE, "boot_block", sr_write_boot_block);
        add(p, OP_ERASE, "erase", sr_erase);
        add(p, OP_ERASE, "slow_block_erase", sr_slow_block_erase);
        add(p, OP_CHIP_ID, "chip_id", sr_chip_id);
        add(p, OP_CHIP_ID, "wrong_id", sr_wrong_id);
    }
}

}  // namespace ds
