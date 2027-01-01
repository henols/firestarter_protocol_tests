/*
 * The test program. It prints one JSON object for each line; ./ptest starts
 * it, and makes the console grid and the reports from the lines.
 *
 *   protocol_tests [--list] [--protocol 0x07] [--op write] [--shield ID] [--chip NAME]
 */

#include "runner.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace ds {
namespace {

const char* const kOperationName[OP_COUNT] = {"read",        "write",    "erase",      "chip_id",
                                              "lock_status", "sdp_lock", "sdp_unlock", "ram_test"};

std::vector<TestCase>& tests() {
    static std::vector<TestCase> all;
    return all;
}

struct Result {
    std::vector<Finding> failures;
    std::vector<Finding> limits;
    std::string unsupported;
    std::vector<uint8_t> messages;
};

Result g_result;

Board* g_board = nullptr;

std::string json(const std::string& s) {
    std::string out = "\"";
    for (const char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            default:
                if ((unsigned char)c < 0x20) {
                    char b[8];
                    snprintf(b, sizeof b, "\\u%04x", (unsigned)c);
                    out += b;
                } else {
                    out += c;
                }
        }
    }
    return out + "\"";
}

std::string json(const std::vector<Finding>& findings) {
    std::string out = "[";
    for (const Finding& f : findings) {
        out += out.size() > 1 ? "," : "";
        out += "{\"rule\":" + json(f.rule) + ",\"datasheet\":" + json(f.cite) + ",\"expected\":" + json(f.expected) +
               ",\"actual\":" + json(f.actual) + ",\"limit\":" + json(f.limit) + ",\"time_us\":" + std::to_string(f.t_us) + ",\"bus_cycles\":[";
        for (size_t i = 0; i < f.cycles.size(); i++) {
            out += (i ? "," : "") + json(f.cycles[i]);
        }
        out += "]}";
    }
    return out + "]";
}

std::string identity(const TestCase& t, const ChipSupport& support, const Board& board) {
    return "\"protocol\":\"0x" + hex(support.protocol) + "\",\"operation\":\"" + kOperationName[t.op] +
           "\",\"chip\":" + json(t.chip) + ",\"test\":" + json(t.name) + ",\"shield\":\"" + board.id() + "\"";
}

/* The text of a rule is "<part>: <what happened>; <what the datasheet asks
 * for> [<file and page>]". */
Finding finding_of(const Violation& v) {
    Finding f;
    f.rule = v.key;
    f.ignored_pulse = v.ignored_pulse;
    f.t_us = v.t_us;
    f.cycles = v.cycles;
    std::string text = v.rule;
    const size_t open = text.rfind(" [");
    if (open != std::string::npos && !text.empty() && text.back() == ']') {
        f.cite = text.substr(open + 2, text.size() - open - 3);
        text.erase(open);
    }
    const size_t split = text.find("; ");
    f.actual = text.substr(0, split);
    f.expected = split == std::string::npos ? "" : text.substr(split + 2);
    return f;
}

/* The outcome checks of an operation: the result of the programmer and the
 * data in the part. */
bool is_outcome(const std::string& rule) {
    return rule == "result" || rule == "data" || rule == "outside_range" || rule == "next_read";
}

/* The part ignored a pulse only because of a rule that no firmware can meet
 * on this board. A wrong result or wrong data after it then follows from that
 * limit, so it is a limit too. Any other failure keeps the test at FAIL. */
void outcome_follows_limit() {
    std::string cause;
    for (const Finding& f : g_result.limits) {
        if (f.ignored_pulse) {
            cause = f.rule;
            break;
        }
    }
    if (cause.empty() || g_result.failures.empty()) {
        return;
    }
    for (const Finding& f : g_result.failures) {
        if (!is_outcome(f.rule)) {
            return;
        }
    }
    for (Finding& f : g_result.failures) {
        f.limit = "the part ignored a pulse because of the limit " + cause + ", and this outcome follows from it";
        g_result.limits.push_back(f);
    }
    g_result.failures.clear();
}

void run(const TestCase& test, const ChipSupport& support, Board& board) {
    g_result = Result();
    g_board = &board;
    const std::string id = identity(test, support, board);
    printf("{\"event\":\"start\",%s}\n", id.c_str());
    fflush(stdout);
    programmer().reset(board);
    try {
        test.run();
    } catch (const Unsupported& e) {
        g_result.unsupported = e.reason;
    }
    detach();
    outcome_follows_limit();
    const char* state = !g_result.unsupported.empty() ? "UNSUPPORTED"
                        : !g_result.failures.empty()  ? "FAIL"
                        : !g_result.limits.empty()    ? "LIMITED"
                                                      : "PASS";
    std::string messages;
    for (const uint8_t id : g_result.messages) {
        messages += (messages.empty() ? "" : ",") + std::to_string(id);
    }
    const std::string statistics = programmer().statistics();
    printf("{\"event\":\"result\",%s,\"state\":\"%s\",\"reason\":%s,\"handler\":%s,\"failures\":%s,"
           "\"limits\":%s,\"messages\":[%s],\"statistics\":%s}\n",
           id.c_str(), state, json(g_result.unsupported).c_str(),
           json(support.handler).c_str(), json(g_result.failures).c_str(), json(g_result.limits).c_str(),
           messages.c_str(), statistics.empty() ? "null" : statistics.c_str());
    fflush(stdout);
}

}  // namespace

Board& board() {
    return *g_board;
}

void add_test(Operation op, const std::string& chip, const std::string& name,
              std::function<void()> run) {
    tests().push_back(TestCase{op, chip, name, std::move(run)});
}

void fail(const std::string& rule, const std::string& cite, const std::string& expected, const std::string& actual) {
    g_result.failures.push_back(Finding{rule, cite, expected, actual, "", now_us(), recent_cycles()});
}

void take_violations(Chip& chip) {
    for (; chip.violations_taken < chip.violations.size(); chip.violations_taken++) {
        const Violation& v = chip.violations[chip.violations_taken];
        Finding f = finding_of(v);
        f.limit = board().limit(v.key);
        (f.limit.empty() ? g_result.failures : g_result.limits).push_back(f);
    }
    for (const Violation& v : board().take_violations()) {
        g_result.failures.push_back(finding_of(v));
    }
}

void note_messages(const std::vector<uint8_t>& ids) {
    /* A read sends one frame for each chunk: keep each id once. */
    g_result.messages.clear();
    for (const uint8_t id : ids) {
        bool known = false;
        for (const uint8_t k : g_result.messages) {
            known = known || k == id;
        }
        if (!known) {
            g_result.messages.push_back(id);
        }
    }
}

std::string hex(uint32_t value, int digits) {
    char b[16];
    snprintf(b, sizeof b, "%0*lX", digits, (unsigned long)value);
    return b;
}

}  // namespace ds

int main(int argc, char** argv) {
    using namespace ds;
    bool list = false;
    long protocol = -1;
    std::string op, shield, chip;
    long skip = 0;
    for (int i = 1; i < argc; i++) {
        const std::string arg = argv[i];
        const char* value = i + 1 < argc ? argv[i + 1] : nullptr;
        if (arg == "--list") {
            list = true;
            continue;
        }
        if (!value) {
            fprintf(stderr, "%s needs a value\n", arg.c_str());
            return 2;
        }
        if (arg == "--protocol") {
            protocol = strtol(value, nullptr, 0);
        } else if (arg == "--op") {
            op = value;
        } else if (arg == "--shield") {
            shield = value;
        } else if (arg == "--chip") {
            chip = value;
        } else if (arg == "--skip") {
            skip = strtol(value, nullptr, 0); /* the first tests that match */
        } else {
            fprintf(stderr, "unknown argument %s\n", arg.c_str());
            return 2;
        }
        i++;
    }

    add_page_flash_tests();
    add_nor_flash_tests();
    add_eprom_tests();
    add_eeprom_28c_tests();
    add_intel_flash_tests();
    add_sram_tests();

    for (Board* b : programmer().boards()) {
        if (!shield.empty() && shield != b->id()) {
            continue;
        }
        for (const TestCase& t : tests()) {
            ChipSupport support;
            if (!programmer().supports(t.chip, &support) || (protocol >= 0 && support.protocol != protocol) ||
                (!op.empty() && op != kOperationName[t.op]) ||
                (!chip.empty() && strcasecmp(chip.c_str(), t.chip.c_str()) != 0)) {
                continue;
            }
            if (skip > 0) {
                skip--;
                continue;
            }
            if (list) {
                printf("{\"event\":\"test\",%s}\n", identity(t, support, *b).c_str());
            } else {
                run(t, support, *b);
            }
        }
    }
    return 0;
}
