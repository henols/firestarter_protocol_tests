/*
 * The assertions of the model self-tests (selftest/).
 */

#pragma once

#include <unity.h>

#include <string>

#include "../socket/chip.h"
#include "truth_table_check.h"

namespace ds {

inline std::string all_text(const Chip& c) {
    return c.violations_text();
}

}  // namespace ds

#define ASSERT_CLEAN(c) TEST_ASSERT_TRUE_MESSAGE((c).violations.empty(), ds::all_text(c).c_str())

/* The rule fired, and its text cites the page. */
#define ASSERT_RULE(c, K, page)                                                                       \
    do {                                                                                              \
        TEST_ASSERT_TRUE_MESSAGE((c).has(K), (std::string("rule " K " did not fire; ") +              \
                                              ds::all_text(c)).c_str());                              \
        TEST_ASSERT_TRUE_MESSAGE((c).text_of(K).find(page) != std::string::npos,                      \
                                 ((c).text_of(K) + " does not cite " page).c_str());                  \
    } while (0)

/* The rule fired, and no other rule did. */
#define ASSERT_ONLY_RULE(c, K, page)                                                                  \
    do {                                                                                              \
        ASSERT_RULE(c, K, page);                                                                      \
        for (const ds::Violation& _v : (c).violations) {                                              \
            TEST_ASSERT_EQUAL_STRING_MESSAGE(K, _v.key.c_str(), ds::all_text(c).c_str());             \
        }                                                                                             \
    } while (0)

/* The part holds the programmed bytes (a model with a mem vector). */
template <class C>
inline void assert_mem(const C& c, uint32_t start, const uint8_t* data, size_t n) {
    for (size_t i = 0; i < n; i++) {
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(data[i], c.mem[start + i], "the part holds the programmed byte");
    }
}
