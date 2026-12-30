/* The operations of the protocol tests (see operations.h). */

#include "operations.h"

#include <algorithm>

namespace ds {

uint8_t pattern(uint32_t i) {
    return (uint8_t)(i * 97u + 1u);
}

uint8_t address_pattern(uint32_t address) {
    const uint8_t b0 = (uint8_t)address;
    const uint8_t b1 = (uint8_t)(address >> 8);
    const uint8_t b2 = (uint8_t)(address >> 16);
    return (uint8_t)(b0 ^ (uint8_t)((b1 << 1) | (b1 >> 7)) ^ (uint8_t)((b2 << 2) | (b2 >> 6)) ^ 0x5A);
}

Request next_command(const Target& t, Operation op) {
    Request c;
    c.chip = t.chip;
    c.op = op;
    c.skip_sdp_unlock = t.skip_sdp_unlock;
    return c;
}

Request first_command(Chip& chip, const Target& t, Operation op) {
    attach(chip, t.pinout, board());
    return next_command(t, op);
}

void check(const Chip& chip, const Outcome& out, const Expect& e) {
    note_messages(out.messages);
    take_violations(chip);
    if (!out.finished) {
        fail("result", e.cite, "the command ends", "the command never ended");
    } else if (e.result == RESULT_OK && out.failed) {
        fail("result", e.cite, "the programmer reports success", "the programmer reported an error");
    } else if (e.result == RESULT_FAILS && !out.failed) {
        fail("result", e.cite, "the programmer reports an error", "the programmer reported success");
    }
}

Outcome run_checked(Chip& chip, const Target& t, const Request& c, const Expect& e, const std::vector<uint8_t>& data) {
    const Outcome out = programmer().run(c, data);
    if (t.read_after) {
        /* The model checks some times (for example the pause after a product
         * ID exit) only at the next access. */
        elapse_us(1);
        chip.read(0, now_us());
    }
    check(chip, out, e);
    return out;
}

void expect_byte(const std::vector<uint8_t>& mem, uint32_t address, uint8_t want, const std::string& cite,
                 const std::string& why) {
    if (mem[address] != want) {
        fail("data", cite, why + ": " + hex(want) + "h at " + hex(address, 5) + "h",
             "the part holds " + hex(mem[address]) + "h");
    }
}

void expect_read_data(const std::vector<uint8_t>& got, const std::vector<uint8_t>& held, uint32_t len,
                      const std::string& cite) {
    if (got.size() != len) {
        fail("data", cite, "the caller gets each byte of the part (" + std::to_string(len) + ")",
             "the caller got " + std::to_string(got.size()) + " bytes");
        return;
    }
    uint32_t wrong = 0, first = 0;
    for (uint32_t i = 0; i < len; i++) {
        if (got[i] != held[i % held.size()]) {
            first = wrong++ ? first : i;
        }
    }
    if (wrong) {
        fail("data", cite,
             "the caller gets " + hex(held[first % held.size()]) + "h, the byte that the part holds at " +
                 hex(first, 5) + "h",
             "the caller got " + hex(got[first]) + "h (" + std::to_string(wrong) + " of " + std::to_string(len) +
                 " bytes are wrong)");
    }
}

Outcome check_write(Chip& chip, const Target& t, uint32_t start, uint32_t len, const Expect& e) {
    std::vector<uint8_t> data(len);
    for (uint32_t i = 0; i < len; i++) {
        data[i] = pattern(i);
    }
    Request c = first_command(chip, t, OP_WRITE);
    c.start = start;
    const std::vector<uint8_t> before = *chip.memory();
    const Outcome out = run_checked(chip, t, c, e, data);
    if (!e.data || out.failed) {
        return out;
    }
    const std::vector<uint8_t>& mem = *chip.memory();
    uint32_t wrong = 0, first = 0;
    for (uint32_t i = 0; i < len; i++) {
        if (mem[start + i] != data[i]) {
            first = wrong++ ? first : i;
        }
    }
    if (wrong) {
        fail("data", e.cite, "the part holds the written byte " + hex(data[first]) + "h at " + hex(start + first, 5) + "h",
             "it holds " + hex(mem[start + first]) + "h (" + std::to_string(wrong) + " of " + std::to_string(len) +
                 " bytes are wrong)");
    }
    for (uint32_t a = 0; a < mem.size(); a++) {
        if ((a < start || a >= start + len) && mem[a] != before[a]) {
            fail("outside_range", e.cite,
                 "no byte outside " + hex(start, 5) + "h-" + hex(start + len - 1, 5) + "h changes",
                 "the byte at " + hex(a, 5) + "h changed from " + hex(before[a]) + "h to " + hex(mem[a]) + "h");
            break;
        }
    }
    return out;
}

Outcome check_read(Chip& chip, const Target& t, const std::string& cite, const Expect& e) {
    std::vector<uint8_t>& mem = *chip.mutable_memory();
    for (uint32_t a = 0; a < mem.size(); a++) {
        mem[a] = address_pattern(a);
    }
    const std::vector<uint8_t> held = mem;
    const Request c = first_command(chip, t, OP_READ);
    const Outcome out = run_checked(chip, t, c, e);
    if (e.data && !out.failed) {
        expect_read_data(out.data, held, (uint32_t)held.size(), cite);
    }
    return out;
}

void check_next_read(Chip& chip, const Target& t, const std::string& cite) {
    const Outcome out = programmer().run(next_command(t, OP_READ), {});
    check(chip, out, Expect().source(cite));
    const std::vector<uint8_t>& mem = *chip.memory();
    size_t wrong = out.data.size() == mem.size() ? 0 : mem.size();
    for (size_t a = 0; a < mem.size() && out.data.size() == mem.size(); a++) {
        wrong += out.data[a] != mem[a];
    }
    if (wrong) {
        fail("next_read", cite, "the part is ready for the next command: a read gives its data",
             std::to_string(wrong) + " of " + std::to_string(mem.size()) + " bytes of the next read are wrong");
    }
}

Outcome check_erase(Chip& chip, const Target& t, uint8_t fill, const Expect& e, uint32_t start) {
    std::vector<uint8_t>& mem = *chip.mutable_memory();
    std::fill(mem.begin(), mem.end(), fill);
    Request c = first_command(chip, t, OP_ERASE);
    c.start = start;
    const Outcome out = run_checked(chip, t, c, e);
    if (e.data && !out.failed) {
        const size_t left = (size_t)std::count_if(mem.begin(), mem.end(), [](uint8_t b) { return b != 0xFF; });
        if (left) {
            const uint32_t a =
                (uint32_t)(std::find_if(mem.begin(), mem.end(), [](uint8_t b) { return b != 0xFF; }) - mem.begin());
            fail("data", e.cite, "every byte is FFh after the erase",
                 std::to_string(left) + " bytes are not FFh; the byte at " + hex(a, 5) + "h is " + hex(mem[a]) + "h");
        }
    }
    if (!out.failed) {
        check_next_read(chip, t, e.cite);
    }
    return out;
}

Outcome check_command(Chip& chip, const Target& t, Operation op, const Expect& e) {
    const Outcome out = run_checked(chip, t, first_command(chip, t, op), e);
    /* A RAM that loses its VCC after the command holds no data. */
    if (!out.failed && op != OP_RAM_TEST) {
        check_next_read(chip, t, e.cite);
    }
    return out;
}

Outcome check_chip_id(Chip& chip, const Target& t, uint16_t id, const Expect& e) {
    std::vector<uint8_t>& mem = *chip.mutable_memory();
    for (uint32_t a = 0; a < mem.size(); a++) {
        mem[a] = address_pattern(a);
    }
    Request c = first_command(chip, t, OP_CHIP_ID);
    c.chip_id = id;
    const Outcome out = run_checked(chip, t, c, e);
    check_next_read(chip, t, e.cite);
    return out;
}

Outcome check_lock_status(Chip& chip, const Target& t, const Expect& e) {
    const Outcome out = run_checked(chip, t, first_command(chip, t, OP_LOCK_STATUS), e);
    if (e.data && !out.has_lock_status) {
        fail("result", e.cite, "the programmer sends the lock status", "it sent no lock status");
    }
    check_next_read(chip, t, e.cite);
    return out;
}

}  // namespace ds
