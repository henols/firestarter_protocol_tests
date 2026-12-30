/*
 * 28C EEPROM. No chip ID test: the datasheets describe user
 * bytes with A9 at 12 V, not a manufacturer code.
 *
 * The clock has only the delays of the programmer, so a maximum time (tBLC, tWP)
 * is checked only against those delays.
 */

#include "../chips/eeprom28c_parts.h"
#include "../harness/operations.h"

namespace ds {
namespace {

using Part = Eeprom28Part;

Target target(const Part& p, const Eeprom28Spec& spec) {
    return target_of(p.name, spec);
}

/* The part ends its own write cycle: tBLC with no byte load starts it, and it
 * lasts tWC. The state of the SDP changes at its end. */
void after_the_write_cycle(Eeprom28& chip, const Eeprom28Spec& spec) {
    elapse_us(spec.t_blc_us + spec.t_wc_us);
    chip.idle(now_us());
}

/* 256 bytes at the top of the part. A part with SDP starts with SDP on. */
void write_top(const Part& p) {
    Eeprom28 chip(p.spec());
    chip.sdp_enabled = p.spec().has_sdp;
    check_write(chip, target(p, p.spec()), p.spec().size - 256, 256, Expect().source(p.spec().cite));
}

/* A write that starts in the middle of a page: each load must end at the page
 * boundary. */
void write_unaligned(const Part& p) {
    Eeprom28 chip(p.spec());
    check_write(chip, target(p, p.spec()), 0x30, 100, Expect().source(p.spec().cite));
}

/* 1024 bytes, with old data in the lower half: the highest
 * address line, and many page loads. */
void write_1024_bytes(const Part& p) {
    Eeprom28 chip(p.spec());
    std::fill(chip.mem.begin(), chip.mem.begin() + p.spec().size / 2, 0x00);
    check_write(chip, target(p, p.spec()), p.spec().size - 1024, 1024, Expect().source(p.spec().cite));
}

/* A byte that did not store reads back its old value. The scenario has no
 * power-up time, so a board that switches VCC cannot fail it. */
void write_with_a_stuck_byte(const Part& p) {
    const Eeprom28Spec spec = no_power_up(p.spec());
    Eeprom28 chip(spec);
    chip.stuck_addresses.insert(0x05);
    check_write(chip, target(p, spec), 0, 64, Expect().fails().source(spec.cite_poll));
}

/* A part whose write cycle does not end shows the complement of DQ7 for
 * ever. The write has no SDP sequence: it starts a cycle of its own, whose
 * end the programmer can only wait for. */
void write_cycle_that_never_ends(const Part& p) {
    const Eeprom28Spec spec = no_power_up(p.spec());
    Eeprom28 chip(spec);
    chip.cycle_never_ends = true;
    Target t = target(p, spec);
    t.skip_sdp_unlock = true;
    check_write(chip, t, 0, 4, Expect().fails().source(spec.cite_poll));
}

/* The six-byte software chip erase. A part without it can answer with a
 * failure, but a reported success must leave every byte FFh. */
void erase(const Part& p) {
    Eeprom28 chip(p.spec());
    chip.sdp_enabled = p.spec().has_sdp;
    Expect e;
    e.source(p.erase_cite);
    check_erase(chip, target(p, p.spec()), 0x00, p.spec().has_software_erase ? e : e.any());
}

/* AA/55/A0 turns SDP on at the end of the write cycle, with no data loaded,
 * and the command bytes are not written. */
void sdp_lock(const Part& p) {
    const Eeprom28Spec& spec = p.spec();
    Eeprom28 chip(spec);
    chip.sdp_enabled = false;
    std::fill(chip.mem.begin(), chip.mem.end(), 0x5A);
    const Outcome out = check_command(chip, target(p, spec), OP_SDP_LOCK, Expect().source(spec.cite_sdp));
    if (!out.failed) {
        after_the_write_cycle(chip, spec);
        expect_that(chip.sdp_enabled.all(), "sdp_state", spec.cite_sdp, "SDP is on", "SDP is off");
        expect_byte(chip.mem, 0x5555 % spec.size, 0x5A, spec.cite_sdp, "command data is not written");
        expect_byte(chip.mem, 0x2AAA % spec.size, 0x5A, spec.cite_sdp, "command data is not written");
    }
}

/* The six-byte sequence turns SDP off at the end of the write cycle. */
void sdp_unlock(const Part& p) {
    const Eeprom28Spec& spec = p.spec();
    Eeprom28 chip(spec);
    chip.sdp_enabled = true;
    std::fill(chip.mem.begin(), chip.mem.end(), 0x5A);
    const Outcome out = check_command(chip, target(p, spec), OP_SDP_UNLOCK, Expect().source(spec.cite_sdp));
    if (!out.failed) {
        after_the_write_cycle(chip, spec);
        expect_that(!chip.sdp_enabled.any(), "sdp_state", spec.cite_sdp, "SDP is off", "SDP is on");
        expect_byte(chip.mem, 0x5555 % spec.size, 0x5A, spec.cite_sdp, "command data is not written");
        expect_byte(chip.mem, 0x2AAA % spec.size, 0x5A, spec.cite_sdp, "command data is not written");
    }
}

void read(const Part& p) {
    Eeprom28 chip(p.spec());
    check_read(chip, target(p, p.spec()), read_cite(p.spec()));
}

}  // namespace

void add_eeprom_28c_tests() {
    for (const Part& p : kEeprom28Parts) {
        const auto add = [&p](Operation op, const char* name, void (*test)(const Part&)) {
            add_test(op, p.name, name, [&p, test]() { test(p); });
        };
        add(OP_READ, "read", read);
        add(OP_WRITE, "top", write_top);
        add(OP_WRITE, "unaligned", write_unaligned);
        add(OP_WRITE, "1024_bytes", write_1024_bytes);
        add(OP_WRITE, "byte_does_not_store", write_with_a_stuck_byte);
        add(OP_WRITE, "cycle_never_ends", write_cycle_that_never_ends);
        add(OP_ERASE, "erase", erase);
        if (p.spec().has_sdp) {
            add(OP_SDP_LOCK, "sdp_lock", sdp_lock);
            add(OP_SDP_UNLOCK, "sdp_unlock", sdp_unlock);
        }
    }
}

}  // namespace ds
