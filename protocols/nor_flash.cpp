/* 5 V NOR flash with unlock cycles. */

#include "../chips/nor_flash_parts.h"
#include "../harness/operations.h"

namespace ds {
namespace {

using Part = NorPart;

Target target(const Part& p, const NorSpec& spec) {
    return target_of(p.name, spec).then_read();
}

/* 64 bytes at the top of the part, which is not address 0: no erase. */
void write_top(const Part& p) {
    NorFlash chip(p.spec());
    check_write(chip, target(p, p.spec()), p.spec().size - 64, 64, Expect().source(p.spec().cite_program));
}

/* A write from address 0 of an erasable row: the chip erase, then the
 * program. The first and the last sector hold old data. */
void write_with_erase(const Part& p) {
    NorFlash chip(p.spec());
    const uint32_t len = 128;
    std::fill(chip.mem.begin(), chip.mem.begin() + 0x100, 0x00);
    std::fill(chip.mem.end() - 0x10, chip.mem.end(), 0x12);
    const Outcome out =
        check_write(chip, target(p, p.spec()), 0, len, Expect().no_data().source(p.spec().cite_program));
    if (out.failed) {
        return;
    }
    for (uint32_t a = 0; a < chip.mem.size(); a++) {
        if (chip.mem[a] != (a < len ? pattern(a) : 0xFF)) {
            expect_byte(chip.mem, a, a < len ? pattern(a) : 0xFF, p.spec().cite_erase,
                        "the chip erase, then the program");
            break;
        }
    }
}

/* A byte that does not program: the write fails. On a part that reports the
 * failure (DQ5), the reset command returns it to the read mode. */
void write_with_a_failing_byte(const Part& p) {
    NorFlash chip(p.spec());
    chip.failing_addresses.insert(3);
    check_write(chip, target(p, p.spec()), 0, 8, Expect().fails().source(p.spec().cite_status));
    if (p.spec().has_dq5) {
        expect_that(chip.in_read_mode(), "reset_after_failure", p.spec().cite_status,
                    "the reset command returns the part to the read mode", "the part is not in the read mode");
    }
}

/* When DQ5 is 1 and DQ7 is not the datum, the algorithm reads DQ7 once more
 * and fails. */
void write_stops_at_dq5(const Part& p) {
    NorFlash chip(p.spec());
    chip.failing_addresses.insert(0);
    Target t = target(p, p.spec());
    t.read_after = false;
    check_write(chip, t, 0, 1, Expect().fails().source(p.spec().cite_status));
    expect_that(chip.dq5_status_reads >= 1, "dq5_seen", p.spec().cite_status, "the programmer polls until DQ5 is 1",
                "it stopped before DQ5 was 1");
    expect_that(chip.dq5_status_reads <= 2, "dq5_polling", p.spec().cite_status,
                "after DQ5 = 1 the algorithm reads DQ7 once more and fails",
                "the programmer read " + std::to_string(chip.dq5_status_reads) + " status bytes with DQ5 = 1");
}

void chip_erase(const Part& p) {
    NorFlash chip(p.spec());
    check_erase(chip, target(p, p.spec()), 0x00, Expect().source(p.spec().cite_erase));
}

/* A part that erases within the maximum of the datasheet is a good part. */
void slow_chip_erase(const Part& p) {
    NorSpec spec = p.spec();
    spec.chip_erase_us = p.erase_max_us;
    NorFlash chip(spec);
    check_erase(chip, target(p, spec), 0x00, Expect().source(p.erase_max_cite));
}

/* An erase at a sector address erases that sector only. */
void sector_erase(const Part& p) {
    const NorSpec& s = p.spec();
    NorFlash chip(s);
    const Outcome out = check_erase(chip, target(p, s), 0x00, Expect().no_data().source(s.cite_erase),
                                    s.sector_starts[p.sector]);
    if (out.failed) {
        return;
    }
    for (int i = 0; i < s.sector_count; i++) {
        const uint32_t first = s.sector_starts[i];
        const uint32_t last = (i + 1 < s.sector_count ? s.sector_starts[i + 1] : s.size) - 1;
        const uint8_t want = i == p.sector ? 0xFF : 0x00;
        if (chip.mem[first] != want || chip.mem[last] != want) {
            expect_byte(chip.mem, chip.mem[first] != want ? first : last, want, s.cite_erase,
                        "sector " + std::to_string(i) + " after the erase of sector " + std::to_string(p.sector));
            break;
        }
    }
}

uint16_t id_of(const Part& p) {
    return (uint16_t)(p.spec().manufacturer_id << 8 | p.spec().device_id);
}

void chip_id(const Part& p) {
    NorFlash chip(p.spec());
    check_chip_id(chip, target(p, p.spec()), id_of(p), Expect().source(p.spec().cite_id));
}

void wrong_chip_id(const Part& p) {
    NorFlash chip(p.spec());
    check_chip_id(chip, target(p, p.spec()), id_of(p) ^ 0x0001, Expect().fails().source(p.spec().cite_id));
}

/* Sector protect verify: 01h protected, 00h not protected. */
void lock_status(const Part& p, bool locked) {
    NorFlash chip(p.spec());
    if (locked) {
        chip.protected_sectors.insert(0);
    }
    const Outcome out = check_lock_status(chip, target(p, p.spec()), Expect().source(p.spec().cite_id));
    if (out.has_lock_status) {
        const uint8_t want = locked ? 0x01 : 0x00;
        expect_that(out.lock_raw == want, "lock_raw", p.spec().cite_id, "the status byte " + hex(want) + "h",
                    "the programmer sent " + hex(out.lock_raw) + "h");
        expect_that((out.lock_decoded == 0x01) == locked, "lock_decode", p.spec().cite_id,
                    locked ? "the programmer reports a protected part" : "the programmer reports a part that is not protected",
                    "it sent the decode " + hex(out.lock_decoded) + "h");
    }
}

void read(const Part& p) {
    NorFlash chip(p.spec());
    check_read(chip, target(p, p.spec()), read_cite(p.spec()));
}

}  // namespace

void add_nor_flash_tests() {
    for (const Part& p : kNorParts) {
        const auto add = [&p](Operation op, const char* name, void (*test)(const Part&)) {
            add_test(op, p.name, name, [&p, test]() { test(p); });
        };
        add(OP_READ, "read", read);
        add(OP_WRITE, "top", write_top);
        add(OP_WRITE, "erase_then_program", write_with_erase);
        add(OP_WRITE, "byte_does_not_program", write_with_a_failing_byte);
        if (p.spec().has_dq5) {
            add(OP_WRITE, "stops_at_dq5", write_stops_at_dq5);
        }
        add(OP_ERASE, "chip_erase", chip_erase);
        if (p.erase_max_us) {
            add(OP_ERASE, "slow_chip_erase", slow_chip_erase);
        }
        add(OP_ERASE, "sector_erase", sector_erase);
        add(OP_CHIP_ID, "chip_id", chip_id);
        add(OP_CHIP_ID, "wrong_id", wrong_chip_id);
        if (p.spec().lock_query == NOR_LQ_SECTOR) {
            add_test(OP_LOCK_STATUS, p.name, "locked", [&p]() { lock_status(p, true); });
            add_test(OP_LOCK_STATUS, p.name, "not_locked", [&p]() { lock_status(p, false); });
        }
    }
}

}  // namespace ds
