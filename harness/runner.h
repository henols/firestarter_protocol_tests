/*
 * The registry of the protocol tests, and the result of the test that runs.
 *
 * Each test runs on every board profile of the programmer. A test ends in one
 * state:
 *   PASS         no datasheet rule broke, and the result and the data are
 *                right
 *   LIMITED      each broken rule is one that no firmware can meet on this
 *                board (Board::limit)
 *   FAIL         the programmer broke a rule, or gave a wrong result
 *   UNSUPPORTED  the board has no route that the part needs, or the programmer
 *                has no such operation, so the test did not run
 */

#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "../socket/socket.h"
#include "programmer.h"

namespace ds {

struct TestCase {
    Operation op;
    std::string chip;
    std::string name;
    std::function<void()> run;
};

/* One finding: a broken rule or a wrong result. */
struct Finding {
    std::string rule;     /* the key of the rule, or "result" or "data" */
    std::string cite;     /* the datasheet file and page */
    std::string expected;
    std::string actual;
    std::string limit;    /* why no firmware can meet the rule on this board, or "" */
    uint64_t t_us;
    std::vector<std::string> cycles; /* the last bus events */
    bool ignored_pulse = false;      /* the part ignored a pulse because of this break */
};

void add_test(Operation op, const std::string& chip, const std::string& name,
              std::function<void()> run);

/* The board of the test that runs. */
Board& board();

/* Records a finding of the test that runs. The test goes on, so the report
 * has every finding. */
void fail(const std::string& rule, const std::string& cite, const std::string& expected, const std::string& actual);

/* Fails the test when `ok` is false. */
inline void expect_that(bool ok, const char* rule, const std::string& cite, const std::string& expected,
                        const std::string& actual) {
    if (!ok) {
        fail(rule, cite, expected, actual);
    }
}

/* Moves the violations of the model to the findings of the test. */
void take_violations(Chip& chip);

/* The message ids of the last command, for the report. */
void note_messages(const std::vector<uint8_t>& ids);

std::string hex(uint32_t value, int digits = 2);

/* The tests of each file in protocols/. */
void add_page_flash_tests();
void add_nor_flash_tests();
void add_eprom_tests();
void add_eeprom_28c_tests();
void add_intel_flash_tests();
void add_sram_tests();

}  // namespace ds
