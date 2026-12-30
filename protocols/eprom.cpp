/* EPROM, and the electrically erasable parts with the same pins. */

#include "../chips/eprom27_parts.h"
#include "../harness/operations.h"

namespace ds {
namespace {

using Part = EpromPart;

Target target(const Part& p) {
    return target_of(p.name, p.spec());
}

void write(const Part& p) {
    Eprom27 chip(p.spec());
    if (p.pulses) {
        chip.pulses_needed[p.start + p.slow_byte] = p.pulses;
    }
    check_write(chip, target(p), p.start, p.len, Expect().source(p.spec().cite_flow));
}

/* Each byte that verifies after n pulses gets n pulses, not more. */
void write_slow_byte(const Part& p) {
    Eprom27 chip(p.spec());
    const uint32_t slow = p.start + 3;
    chip.pulses_needed[slow] = 3;
    const Outcome out = check_write(chip, target(p), p.start, 16, Expect().source(p.spec().cite_flow));
    if (!out.failed) {
        expect_that(chip.pulses[slow] == 3, "pulse_count", p.spec().cite_flow, "three pulses for the slow byte",
                    std::to_string(chip.pulses[slow]) + " pulses");
    }
}

/* A byte that never verifies gets the maximum count of pulses, where the
 * datasheet gives one, then the write fails. */
void write_byte_never_programs(const Part& p) {
    Eprom27 chip(p.spec());
    const uint32_t bad = p.start + 5;
    chip.pulses_needed[bad] = 1000;
    check_write(chip, target(p), p.start, 8, Expect().fails().source(p.spec().cite_flow));
    if (p.spec().max_pulses == kNoPulseLimit) {
        return; /* the datasheet gives no count */
    }
    expect_that(chip.pulses[bad] == p.spec().max_pulses, "pulse_limit", p.spec().cite_flow,
                std::to_string(p.spec().max_pulses) + " pulses, then FAIL",
                std::to_string(chip.pulses[bad]) + " pulses");
}

void erase(const Part& p) {
    Eprom27 chip(p.spec());
    const Outcome out = check_erase(chip, target(p), 0x00, Expect().source(p.spec().cite_erase));
    if (!out.failed) {
        expect_that(chip.erases == 1, "erase_count", p.one_erase, "one erase pulse",
                    std::to_string(chip.erases) + " erase pulses");
    }
}

void chip_id(const Part& p) {
    Eprom27 chip(p.spec());
    check_chip_id(chip, target(p), p.chip_id, Expect().source(p.spec().cite_id));
}

void wrong_chip_id(const Part& p) {
    Eprom27 chip(p.spec());
    check_chip_id(chip, target(p), p.chip_id ^ 0x0001, Expect().fails().source(p.spec().cite_id));
}

void read(const Part& p) {
    Eprom27 chip(p.spec());
    check_read(chip, target(p), read_cite(p.spec()));
}

}  // namespace

void add_eprom_tests() {
    for (const Part& p : kEpromParts) {
        const auto add = [&p](Operation op, const char* name, void (*test)(const Part&)) {
            add_test(op, p.name, name, [&p, test]() { test(p); });
        };
        add(OP_READ, "read", read);
        add(OP_WRITE, "write", write);
        /* The limit of the pulse count: not for a part with one long pulse. */
        if (p.spec().max_pulses > 1) {
            add(OP_WRITE, "slow_byte", write_slow_byte);
            add(OP_WRITE, "byte_never_programs", write_byte_never_programs);
        }
        if (p.one_erase) {
            add(OP_ERASE, "erase", erase);
        }
        if (p.chip_id) {
            add(OP_CHIP_ID, "chip_id", chip_id);
            add(OP_CHIP_ID, "wrong_id", wrong_chip_id);
        }
    }
}

}  // namespace ds
