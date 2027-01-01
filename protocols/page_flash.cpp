/*
 * 5 V page flash: a page load, then one write cycle.
 *
 * "Note 0550B" is the Atmel application note "Software Chip Erase",
 * Memory_Datasheets/04/Atmel_AT29_Software_Chip_Erase_0550B.pdf.
 */

#include "../chips/page_flash_parts.h"
#include "../harness/operations.h"

namespace ds {
namespace {

using Part = PageFlashPart;

Target target(const Part& p, const PageFlashSpec& spec) {
    return target_of(p.name, spec);
}

/* Two pages at the top of the part: the highest address line. */
void write_top(const Part& p) {
    PageFlash chip(p.spec());
    const uint32_t len = 2 * p.spec().page_size;
    std::fill(chip.mem.begin(), chip.mem.end(), 0x00);
    check_write(chip, target(p, p.spec()), p.spec().size - len, len, Expect().source(p.spec().cite_page));
}

/* Each page load of a part with SDP on starts with AA/55/A0. */
void write_with_sdp_on(const Part& p) {
    PageFlash chip(p.spec());
    chip.sdp_enabled = true;
    std::fill(chip.mem.begin(), chip.mem.end(), 0x00);
    const Outcome out = check_write(chip, target(p, p.spec()), 0, 512, Expect().source(p.spec().cite_sdp));
    if (!out.failed) {
        expect_that(chip.sdp_enabled, "sdp_state", p.spec().cite_sdp, "the data protection is on after the write",
                    "it is off");
    }
}

/* A write of half a page must not make the other half indeterminate. The
 * bytes of the write hold the new data, or the old data after a failure. */
void write_half_page(const Part& p) {
    PageFlash chip(p.spec());
    std::fill(chip.mem.begin(), chip.mem.end(), 0x5A);
    const uint32_t half = p.spec().page_size / 2;
    const std::vector<uint8_t> data(half, 0x00);
    const Target t = target(p, p.spec());
    Request c = first_command(chip, t, OP_WRITE);
    c.start = half;
    const Outcome out = run_checked(chip, t, c, Expect().any(), data);
    for (uint32_t a = 0; a < half; a++) {
        if (chip.mem[a] != 0x5A) {
            expect_byte(chip.mem, a, 0x5A, p.spec().cite_page, "a byte outside the write does not change");
            break;
        }
    }
    for (uint32_t a = half; a < 2 * half; a++) {
        const uint8_t v = chip.mem[a];
        if (v != 0x00 && (v != 0x5A || !out.failed)) {
            expect_byte(chip.mem, a, 0x00, p.spec().cite_page, "the part holds the written byte");
            break;
        }
    }
}

/* DQ7 shows the true data only when the write cycle is complete. The scenario
 * has no power-up time, so a board that switches VCC cannot fail it. */
void write_cycle_that_never_ends(const Part& p) {
    const PageFlashSpec spec = no_power_up(p.spec());
    PageFlash chip(spec);
    chip.cycle_never_ends = true;
    check_write(chip, target(p, spec), 0, p.spec().page_size, Expect().fails().source(p.spec().cite_page));
}

/* The 6-byte chip erase, then the end of the erase. */
void erase(const Part& p) {
    PageFlash chip(p.spec());
    const Outcome out = check_erase(chip, target(p, p.spec()), 0x00, Expect().source(p.spec().cite_erase));
    if (!out.failed) {
        expect_that(chip.idle(now_us()), "erase_end", p.spec().cite_erase, "the erase is over when the command ends",
                    "the part is still busy");
    }
}

/* A locked boot block disables the chip erase: the command must fail. */
void erase_with_locked_boot_block(const Part& p) {
    PageFlash chip(p.spec());
    chip.upper_boot_block_locked = true;
    check_erase(chip, target(p, p.spec()), 0x00, Expect().fails().source(p.spec().cite_lockout));
}

/* A page in a locked boot block keeps its data. The write must fail, also
 * when DQ7 of the old byte is already the DQ7 of the new byte: here 00h
 * holds and 55h is written. */
void write_into_locked_boot_block(const Part& p, bool upper) {
    PageFlash chip(p.spec());
    const uint32_t page = p.spec().page_size;
    const uint32_t start = upper ? p.spec().size - page : 0;
    chip.lower_boot_block_locked = !upper;
    chip.upper_boot_block_locked = upper;
    std::fill(chip.mem.begin(), chip.mem.end(), 0x00);
    const std::vector<uint8_t> data(page, 0x55);
    const Target t = target(p, p.spec());
    Request c = first_command(chip, t, OP_WRITE);
    c.start = start;
    run_checked(chip, t, c, Expect().fails().source(p.spec().cite_lockout), data);
}

/* A lock changes only its own block: the page after the lower block takes
 * the write. */
void write_next_to_locked_boot_block(const Part& p) {
    PageFlash chip(p.spec());
    chip.lower_boot_block_locked = true;
    check_write(chip, target(p, p.spec()), p.spec().boot_block_size, p.spec().page_size,
                Expect().source(p.spec().cite_lockout));
}

void chip_id(const Part& p) {
    PageFlash chip(p.spec());
    check_chip_id(chip, target(p, p.spec()).then_read(), p.chip_id, Expect().source(p.id_cite));
}

/* The row of another part: the programmer must see the difference. */
void wrong_chip_id(const Part& p) {
    PageFlash chip(p.spec());
    check_chip_id(chip, target(p, p.spec()).then_read(), p.chip_id ^ 0x0001, Expect().fails().source(p.id_cite));
}

void read(const Part& p) {
    PageFlash chip(p.spec());
    check_read(chip, target(p, p.spec()), read_cite(p.spec()));
}

void lock_status(const Part& p, bool locked) {
    PageFlash chip(p.spec());
    chip.lower_boot_block_locked = locked;
    const Outcome out = check_lock_status(chip, target(p, p.spec()).then_read(), Expect().source(p.lock_cite));
    if (out.has_lock_status) {
        const uint8_t raw = locked ? 0xFF : 0xFE;
        expect_that(out.lock_raw == raw, "lock_raw", p.lock_cite, "the status byte " + hex(raw) + "h",
                    "the programmer sent " + hex(out.lock_raw) + "h");
        expect_that((out.lock_decoded == 0x01) == locked, "lock_decode", p.lock_cite,
                    locked ? "the programmer reports a locked part" : "the programmer reports a part that is not locked",
                    "it sent the decode " + hex(out.lock_decoded) + "h");
    }
}

}  // namespace

void add_page_flash_tests() {
    for (const Part& p : kPageFlashParts) {
        const auto add = [&p](Operation op, const char* name, void (*test)(const Part&)) {
            add_test(op, p.name, name, [&p, test]() { test(p); });
        };
        add(OP_READ, "read", read);
        add(OP_WRITE, "top_pages", write_top);
        add(OP_WRITE, "sdp_on", write_with_sdp_on);
        add(OP_WRITE, "half_page", write_half_page);
        add(OP_WRITE, "cycle_never_ends", write_cycle_that_never_ends);
        add(OP_ERASE, "chip_erase", erase);
        add(OP_CHIP_ID, "chip_id", chip_id);
        add(OP_CHIP_ID, "wrong_id", wrong_chip_id);
        if (p.lock_cite) {
            add(OP_ERASE, "locked_boot_block", erase_with_locked_boot_block);
            add_test(OP_WRITE, p.name, "locked_lower_block", [&p]() { write_into_locked_boot_block(p, false); });
            add_test(OP_WRITE, p.name, "locked_upper_block", [&p]() { write_into_locked_boot_block(p, true); });
            add(OP_WRITE, "next_to_locked_block", write_next_to_locked_boot_block);
            add_test(OP_LOCK_STATUS, p.name, "locked", [&p]() { lock_status(p, true); });
            add_test(OP_LOCK_STATUS, p.name, "not_locked", [&p]() { lock_status(p, false); });
        }
    }
}

}  // namespace ds
