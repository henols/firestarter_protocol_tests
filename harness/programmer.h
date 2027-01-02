/*
 * The interface to the programmer under test: some firmware on some hardware.
 * The protocol tests ask for an operation on a chip, by its name, and check
 * what the chip and the caller got. How the programmer knows the chip, which
 * algorithm it takes and how it drives the board is its own matter.
 *
 * To test another programmer, write another adapter (adapters/) with this
 * interface.
 */

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "../socket/board.h"

namespace ds {

enum Operation {
    OP_READ,
    OP_WRITE,
    OP_ERASE,
    OP_CHIP_ID,
    OP_LOCK_STATUS,
    OP_SDP_LOCK,
    OP_SDP_UNLOCK,
    OP_RAM_TEST,
    OP_COUNT
};

/* The name of an operation on the command line and in the JSON lines. */
inline const char* operation_name(Operation op) {
    static const char* const kName[OP_COUNT] = {"read",        "write",    "erase",      "chip_id",
                                                "lock_status", "sdp_lock", "sdp_unlock", "ram_test"};
    return kName[op];
}

/* One command to the programmer. */
struct Request {
    std::string chip;             /* the name in the chip table of the family (chips/) */
    Operation op = OP_READ;
    uint32_t start = 0;           /* the first address of a write, or the sector of an erase */
    uint16_t chip_id = 0;         /* OP_CHIP_ID: manufacturer << 8 | device */
    bool skip_sdp_unlock = false; /* a write with no software data protection sequence */
};

/* What the caller gets back. */
struct Outcome {
    bool failed = false;          /* the programmer reports an error */
    bool finished = true;         /* false: the command never ended */
    std::vector<uint8_t> data;    /* the data of a read */
    bool has_lock_status = false; /* the programmer gave a lock status */
    uint8_t lock_raw = 0;         /* the byte that it read from the part */
    uint8_t lock_decoded = 0;     /* 01h: protected */
    std::vector<uint8_t> messages; /* the ids of its messages, for the report */
};

/* How the programmer serves a chip. */
struct ChipSupport {
    uint8_t protocol = 0;          /* the number that groups the chip in a run and in the report */
    std::string handler;           /* the source file of the algorithm */
};

class Programmer {
public:
    virtual ~Programmer() {}

    /* The hardware that it runs on, one Board for each profile. */
    virtual std::vector<Board*> boards() = 0;

    /* False: the programmer does not know the chip, so no test runs for it. */
    virtual bool supports(const std::string& chip, ChipSupport* support) = 0;

    /* Before each test. */
    virtual void reset(Board& board) = 0;

    /* Runs one command on the part in the socket. `data`: the bytes of a
     * write. Throws Unsupported (socket.h) for an operation that the
     * programmer does not have. */
    virtual Outcome run(const Request& request, const std::vector<uint8_t>& data) = 0;

    /* After each test: a JSON object with statistics of the test, for the
     * report, or "" for none. A statistic never changes the state of a test. */
    virtual std::string statistics() { return ""; }
};

/* The programmer that is linked into the test program. */
Programmer& programmer();

}  // namespace ds
