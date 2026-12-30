/*
 * SRAM, NV SRAM and F-RAM.
 *
 * A non-volatile part gets a write, then a read of the same data. A volatile
 * part keeps its data only while VCC is on, so its write test checks the data
 * that the part held when VCC went off, and its read test has data of its own.
 */

#include "../chips/sram_parts.h"
#include "../harness/operations.h"

namespace ds {
namespace {

using Part = SramPart;

std::string cite_of(const SramSpec& spec) {
    return spec.truth.cite ? spec.truth.cite : spec.cite_write;
}

/* Writes the whole part with address_pattern(), so a wrong address line gives
 * wrong data. */
Outcome write_row(Sram& chip, const Target& t, std::vector<uint8_t>& sent) {
    sent.resize(chip.memory()->size());
    for (uint32_t i = 0; i < sent.size(); i++) {
        sent[i] = address_pattern(i);
    }
    return programmer().run(first_command(chip, t, OP_WRITE), sent);
}

void write(const Part& p) {
    const SramSpec spec = with_dip_pins(p.spec());
    Sram chip(spec);
    std::vector<uint8_t> sent;
    const Outcome out = write_row(chip, target_of(p.name, spec), sent);
    check(chip, out, Expect().source(cite_of(spec)));
    if (out.failed) {
        return;
    }
    const std::vector<uint8_t>& held = chip.held();
    for (uint32_t i = 0; i < sent.size(); i++) {
        if (held[i % held.size()] != sent[i]) {
            expect_byte(held, i % (uint32_t)held.size(), sent[i], cite_of(spec), "the part holds the written byte");
            break;
        }
    }
}

void write_then_read(const Part& p) {
    const SramSpec spec = with_dip_pins(p.spec());
    Sram chip(spec);
    const Target t = target_of(p.name, spec);
    std::vector<uint8_t> sent;
    Outcome out = write_row(chip, t, sent);
    if (!out.failed) {
        out = programmer().run(next_command(t, OP_READ), {});
    }
    check(chip, out, Expect().source(cite_of(spec)));
    if (!out.failed) {
        expect_read_data(out.data, sent, (uint32_t)sent.size(), cite_of(spec));
    }
}

/* The caller gets the bytes that the part held while VCC was on. A volatile part
 * can lose the data of the test when VCC goes on, so the check takes the data
 * from the part and not from the test. */
void read(const Part& p) {
    const SramSpec spec = with_dip_pins(p.spec());
    Sram chip(spec);
    const Outcome out =
        check_read(chip, target_of(p.name, spec), cite_of(spec), Expect().no_data());
    if (!out.failed) {
        expect_read_data(out.data, chip.held(), spec.size, cite_of(spec));
    }
}

/* The RAM test is a March C- of the programmer, not a datasheet algorithm: a
 * good part passes, and a part with a fault that March C- detects fails. The
 * data backgrounds 00h, 55h, 33h and 0Fh find each short of two data pins. */
const char* const kMarch =
    "March C- (van de Goor): detects stuck-at, transition, coupling and address decoder faults";

enum Fault { GOOD, STUCK_BIT, OPEN_ADDRESS_LINE };

void ram_test(const Part& p, Fault fault) {
    const SramSpec spec = with_dip_pins(p.spec());
    Sram chip(spec);
    Expect e;
    e.source(kMarch);
    if (fault == STUCK_BIT) {
        chip.stuck_address = spec.size - 3;
        chip.stuck_mask = 0x10;
        chip.stuck_value = 0x10;
        e.fails();
    } else if (fault == OPEN_ADDRESS_LINE) {
        chip.open_address_bit = spec.size / 2;
        e.fails();
    }
    check_command(chip, target_of(p.name, spec), OP_RAM_TEST, e);
}

struct CellFaultCase {
    const char* name;
    Sram::CellFault fault;
};

typedef Sram::CellFault F;
const CellFaultCase kCellFaults[] = {
    {"bit_cannot_rise", {F::NO_RISE, 0x000, 0, 0x01}},
    {"bit_cannot_fall", {F::NO_FALL, 0x400, 0, 0x01}},
    {"lower_byte_inverts_a_bit", {F::COUPLING_INVERTS, 0x040, 0x030, 0x01}},
    {"higher_byte_inverts_a_bit", {F::COUPLING_INVERTS, 0x030, 0x040, 0x01}},
    {"lower_byte_clears_a_bit", {F::COUPLING_CLEARS, 0x060, 0x050, 0x02}},
    {"higher_byte_clears_a_bit", {F::COUPLING_CLEARS, 0x050, 0x060, 0x02}},
    {"d0_d1_shorted", {F::SHORTED_DATA_PINS, 0, 0, 0x03}},
    {"d3_d7_shorted", {F::SHORTED_DATA_PINS, 0, 0, 0x88}},
};

void ram_test_with(const Part& p, const Sram::CellFault& fault) {
    const SramSpec spec = with_dip_pins(p.spec());
    Sram chip(spec);
    chip.fault = fault;
    check_command(chip, target_of(p.name, spec), OP_RAM_TEST, Expect().fails().source(kMarch));
}

}  // namespace

void add_sram_tests() {
    for (const Part& p : kSramParts) {
        const auto add = [&p](Operation op, const char* name, void (*test)(const Part&)) {
            add_test(op, p.name, name, [&p, test]() { test(p); });
        };
        add(OP_READ, "read", read);
        if (p.spec().retention) { /* volatile */
            add(OP_WRITE, "write", write);
            add_test(OP_RAM_TEST, p.name, "good_part", [&p]() { ram_test(p, GOOD); });
            add_test(OP_RAM_TEST, p.name, "stuck_bit", [&p]() { ram_test(p, STUCK_BIT); });
            add_test(OP_RAM_TEST, p.name, "open_address_line",
                     [&p]() { ram_test(p, OPEN_ADDRESS_LINE); });
            for (const CellFaultCase& c : kCellFaults) {
                add_test(OP_RAM_TEST, p.name, c.name, [&p, &c]() { ram_test_with(p, c.fault); });
            }
        } else {
            add(OP_WRITE, "write_then_read", write_then_read);
        }
    }
}

}  // namespace ds
