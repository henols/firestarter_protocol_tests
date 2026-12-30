/*
 * The operations of the protocol tests: write, read, erase, chip ID, lock
 * status, and the commands with no data. A test gives:
 *
 *   - the model of the part, with any state that the test needs before the
 *     command (for example SDP on, a byte that needs three pulses),
 *   - the Target: the name of the chip and its datasheet pinout,
 *   - what the run must show (Expect).
 *
 * Each function runs the command of the programmer on the part in the socket and makes the
 * checks that every test of that operation makes. A test adds only the checks
 * that are its own. A check that fails is recorded and the test goes on.
 */

#pragma once

#include <string>
#include <vector>

#include "../socket/pinout.h"
#include "runner.h"

namespace ds {

/* The part of a test. */
struct Target {
    std::string chip;             /* the name of the part, for the programmer */
    Pinout pinout;                /* the pins, as the datasheet draws them */
    bool read_after = false;      /* one read of the part after the command, as the next command makes it */
    bool skip_sdp_unlock = false; /* a write with no software data protection sequence */

    Target& then_read() { read_after = true; return *this; }
};

template <class Spec>
Target target_of(const char* chip, const Spec& spec) {
    Target t;
    t.chip = chip;
    t.pinout = spec.pinout;
    return t;
}

enum Result {
    RESULT_OK,    /* the programmer reports no error */
    RESULT_FAILS, /* the programmer reports an error: the datasheet flow ends at FAIL */
    RESULT_ANY,   /* either: the test checks the data only after a pass */
};

struct Expect {
    Result result = RESULT_OK;
    bool data = true;  /* check the data after a pass */
    std::string cite;  /* the source of the result and data checks */

    Expect& fails() { result = RESULT_FAILS; return *this; }
    Expect& any() { result = RESULT_ANY; return *this; }
    Expect& no_data() { data = false; return *this; }
    Expect& source(const std::string& c) { cite = c; return *this; }
};

/* The test data: the byte at offset i of a write. */
uint8_t pattern(uint32_t i);

/* A byte for each address. A change of any one address bit changes one bit
 * of the byte, so a stuck, open or swapped address line gives wrong data. */
uint8_t address_pattern(uint32_t address);

/* The next command on the part that is in the socket. */
Request next_command(const Target& t, Operation op);

/* Puts the part in the socket and gives the first command. */
Request first_command(Chip& chip, const Target& t, Operation op);

/* Runs the command, makes the read of Target::read_after, and checks the
 * rules of the part and the result. */
Outcome run_checked(Chip& chip, const Target& t, const Request& c, const Expect& e = Expect(),
                    const std::vector<uint8_t>& data = {});

/* The checks of a run that already ended. */
void check(const Chip& chip, const Outcome& out, const Expect& e);

/* Write `len` bytes of pattern() at `start`. After a pass the part holds each
 * byte, and no byte outside the range changed. */
Outcome check_write(Chip& chip, const Target& t, uint32_t start, uint32_t len, const Expect& e = Expect());

/* Read: the part holds address_pattern(), and the caller reads the whole part.
 * After a pass the caller got each byte that the part holds at its address. `cite`: the
 * read row of the mode table. */
Outcome check_read(Chip& chip, const Target& t, const std::string& cite, const Expect& e = Expect());

/* The next command after a command: a read gives the data of the part. It does
 * not when the command left the part busy or in a mode such as Software ID.
 * The checks of erase, chip ID, lock status and SDP commands make this read. */
void check_next_read(Chip& chip, const Target& t, const std::string& cite);

/* Erase from `start`. The part holds `fill` in every byte. After a pass every
 * byte is FFh. A test that erases one sector gives no_data() and checks the
 * bytes itself. */
Outcome check_erase(Chip& chip, const Target& t, uint8_t fill, const Expect& e = Expect(), uint32_t start = 0);

/* Chip ID: a pass means that the part gave the codes `id`. A wrong code must
 * fail, so a programmer that does not compare cannot pass. */
Outcome check_chip_id(Chip& chip, const Target& t, uint16_t id, const Expect& e = Expect());

/* Lock status: the byte of the part and the decode. When the expectation
 * checks the data, the programmer must send both. */
Outcome check_lock_status(Chip& chip, const Target& t, const Expect& e = Expect());

/* A command with no data (SDP lock and unlock). */
Outcome check_command(Chip& chip, const Target& t, Operation op, const Expect& e = Expect());

/* The byte that the part holds at `address` is `want`. */
void expect_byte(const std::vector<uint8_t>& mem, uint32_t address, uint8_t want, const std::string& cite,
                 const std::string& why);

/* The caller got `len` bytes, and each is the byte of `held` at its address. */
void expect_read_data(const std::vector<uint8_t>& got, const std::vector<uint8_t>& held, uint32_t len,
                      const std::string& cite);

/* The citation of a read test: the truth table of the spec, else the part. */
template <class Spec>
std::string read_cite(const Spec& spec) {
    return spec.truth.cite ? spec.truth.cite : spec.part;
}

/* The spec without its power-up times (tPUR, tPUW). A scenario that tests
 * one other rule runs on it, so a board that switches VCC cannot
 * fail the scenario. */
template <class Spec>
Spec no_power_up(const Spec& spec) {
    Spec s = spec;
    s.t_pur_us = 0;
    s.t_puw_us = 0;
    return s;
}

}  // namespace ds
