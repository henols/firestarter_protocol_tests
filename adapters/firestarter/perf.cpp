/*
 * The cost clock of a timed build. The firmware sources are compiled with
 * -finstrument-functions, so each call of a firmware function enters
 * __cyg_profile_func_enter(). The compiler also instruments a function at the
 * place where it is inlined, so the calls follow the source and not the
 * inlining of the host compiler. A cost has the name of the function as key.
 *
 * The costs are fractions of a microsecond and the socket clock counts whole
 * microseconds. The costs therefore go into a nanosecond accumulator, and each
 * whole microsecond goes to the clock. The explicit waits of a phase are the
 * rest of its clock change.
 */

#include "perf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <algorithm>
#include <unordered_map>
#include <vector>

#include "../../harness/json.h"
#include "../../socket/socket.h"

/* The cost table of the board: mcu/<board>.h, from CMakeLists.txt. */
#ifndef PTEST_MCU_HEADER
#error "a timed build needs PTEST_MCU_HEADER"
#endif
#include PTEST_MCU_HEADER

/* A function that the symbol file names. Its address gives the load offset
 * of the program. */
extern "C" __attribute__((noinline)) void ptest_perf_anchor(void) {
    __asm__ __volatile__("");
}

namespace ds {
namespace firestarter {
namespace perf {
namespace {

const char* const kPrimitiveName[] = {
    "data_write", "data_output",  "data_input",  "data_read",       "latch_enable",      "ce",
    "oe",         "latch_write",  "micros",      "millis",          "watchdog",          "host_gone",
    "voltage",    "serial_write", "serial_byte", "serial_read",     "programmer_mode",   "communication_mode"};

static_assert(sizeof kPrimitiveName / sizeof kPrimitiveName[0] == P_COUNT, "a name for each primitive");

enum Kind { K_WAIT, K_PRIMITIVE, K_CALL, K_COUNT };

const int64_t kNoCost = -1;

int64_t ns_of(double us) {
    return (int64_t)(us * 1000.0 + 0.5);
}

struct Function {
    std::string name;
    int64_t cost_ns = kNoCost;
};

struct Command {
    std::string op;
    uint64_t ns[PHASE_COUNT][K_COUNT] = {};
    std::vector<uint64_t> calls;     /* by function index, in the transfer phase */
    uint64_t primitives[P_COUNT] = {}; /* in the transfer phase */
};

/* A direct-mapped cache of the function index in front of the map: a few
 * functions make nearly all the calls. */
struct Slot {
    void* fn = nullptr;
    uint32_t index = 0;
    int64_t cost_ns = kNoCost;
};

const size_t kSlots = 1024;

struct State {
    bool symbols_loaded = false;
    std::vector<std::pair<uintptr_t, std::string>> symbols; /* run-time address, name; sorted */
    std::unordered_map<void*, uint32_t> index;
    std::vector<Function> functions;
    Slot slots[kSlots];
    int64_t primitive_ns[P_COUNT];
    uint64_t pending_ns = 0;
    uint64_t charged_ns = 0; /* all the costs, for the waits */
    bool active = false;
    Phase phase = PHASE_SETUP;
    /* The clock, the charged costs and the accumulator at the start of the
     * phase. */
    uint64_t mark_us = 0;
    uint64_t mark_charged_ns = 0;
    uint64_t mark_pending_ns = 0;
    Command command;
    std::string done; /* the JSON of the ended commands of the test */
    std::string problem;
};

State make_state() {
    State s;
    for (int i = 0; i < P_COUNT; i++) {
        s.primitive_ns[i] = kNoCost;
    }
    const McuCosts& c = costs();
    for (size_t i = 0; i < c.primitive_count; i++) {
        s.primitive_ns[c.primitives[i].primitive] = ns_of(c.primitives[i].us);
    }
    return s;
}

State& state() {
    static State s = make_state();
    return s;
}

/* The bare name: "f(int)" gives "f". */
std::string bare(const std::string& name) {
    const size_t open = name.find('(');
    return open == std::string::npos ? name : name.substr(0, open);
}

/* The symbol file <program>.syms has the output of nm -C --defined-only. */
void load_symbols(State& s) {
    s.symbols_loaded = true;
    char exe[4096];
    const ssize_t n = readlink("/proc/self/exe", exe, sizeof exe - 6);
    if (n <= 0) {
        s.problem = "the program cannot find its own path, so the function names are unknown";
        return;
    }
    exe[n] = 0;
    const std::string path = std::string(exe) + ".syms";
    FILE* f = fopen(path.c_str(), "r");
    if (!f) {
        s.problem = "no symbol file " + path + ", so the function names are unknown";
        return;
    }
    std::vector<std::pair<uintptr_t, std::string>> file;
    uintptr_t anchor = 0;
    char line[4096];
    while (fgets(line, sizeof line, f)) {
        char* end = nullptr;
        const unsigned long long address = strtoull(line, &end, 16);
        if (end == line || end[0] != ' ' || !strchr("TtWw", end[1]) || end[2] != ' ') {
            continue;
        }
        std::string name = end + 3;
        while (!name.empty() && (name.back() == '\n' || name.back() == '\r')) {
            name.pop_back();
        }
        name = bare(name);
        if (name == "ptest_perf_anchor") {
            anchor = (uintptr_t)address;
        }
        file.emplace_back((uintptr_t)address, name);
    }
    fclose(f);
    if (!anchor) {
        s.problem = "the symbol file " + path + " has no ptest_perf_anchor";
        return;
    }
    const uintptr_t offset = (uintptr_t)&ptest_perf_anchor - anchor;
    for (auto& entry : file) {
        entry.first += offset;
    }
    std::sort(file.begin(), file.end());
    s.symbols = std::move(file);
}

std::string name_of(State& s, void* fn) {
    if (!s.symbols_loaded) {
        load_symbols(s);
    }
    const auto it = std::lower_bound(s.symbols.begin(), s.symbols.end(), std::make_pair((uintptr_t)fn, std::string()));
    if (it != s.symbols.end() && it->first == (uintptr_t)fn) {
        return it->second;
    }
    char b[32];
    snprintf(b, sizeof b, "?%p", fn);
    return b;
}

uint32_t function_index(State& s, void* fn) {
    const auto found = s.index.find(fn);
    if (found != s.index.end()) {
        return found->second;
    }
    Function f;
    f.name = name_of(s, fn);
    const McuCosts& c = costs();
    for (size_t i = 0; i < c.call_count; i++) {
        if (f.name == c.calls[i].function) {
            f.cost_ns = ns_of(c.calls[i].us);
            break;
        }
    }
    const uint32_t i = (uint32_t)s.functions.size();
    s.functions.push_back(f);
    s.index.emplace(fn, i);
    return i;
}

void add(State& s, Kind kind, uint64_t ns) {
    s.command.ns[s.phase][kind] += ns;
    s.charged_ns += ns;
    s.pending_ns += ns;
    if (s.pending_ns >= 1000) {
        elapse_us(s.pending_ns / 1000);
        s.pending_ns %= 1000;
    }
}

std::string number(double us) {
    char b[32];
    snprintf(b, sizeof b, "%.3f", us);
    return b;
}

/* The clock moved by the waits and by the costs that left the accumulator.
 * The rest of the clock change since the mark is the waits of the phase. */
void close_phase(State& s) {
    const int64_t pushed_ns = (int64_t)(s.charged_ns - s.mark_charged_ns) - ((int64_t)s.pending_ns - (int64_t)s.mark_pending_ns);
    s.command.ns[s.phase][K_WAIT] += (uint64_t)((int64_t)(now_us() - s.mark_us) * 1000 - pushed_ns);
    s.mark_us = now_us();
    s.mark_charged_ns = s.charged_ns;
    s.mark_pending_ns = s.pending_ns;
}

/* [count, cost in us] or [count, null] when there is no table entry. */
std::string count_and_cost(uint64_t count, int64_t cost_ns) {
    return "[" + std::to_string(count) + "," + (cost_ns == kNoCost ? "null" : number(count * cost_ns / 1000.0)) + "]";
}

}  // namespace

void charge(Primitive p, uint32_t count) {
    State& s = state();
    if (!s.active) {
        return;
    }
    if (s.phase == PHASE_TRANSFER) {
        s.command.primitives[p] += count;
    }
    if (s.primitive_ns[p] != kNoCost) {
        add(s, K_PRIMITIVE, (uint64_t)s.primitive_ns[p] * count);
    }
}

void reset_test() {
    State& s = state();
    s.active = false;
    s.done.clear();
    s.pending_ns = 0;
}

void begin_command(const char* operation) {
    State& s = state();
    s.command = Command();
    s.command.op = operation;
    s.command.calls.assign(s.functions.size(), 0);
    s.phase = PHASE_SETUP;
    s.mark_us = now_us();
    s.mark_charged_ns = s.charged_ns;
    s.mark_pending_ns = s.pending_ns;
    s.active = true;
}

void phase(Phase p) {
    State& s = state();
    if (s.active) {
        close_phase(s);
    }
    s.phase = p;
}

void end_command(uint32_t bytes, bool failed) {
    State& s = state();
    if (!s.active) {
        return;
    }
    close_phase(s);
    s.active = false;
    const Command& c = s.command;
    static const char* const kPhase[PHASE_COUNT] = {"setup", "transfer", "end"};
    std::string out = "{\"op\":" + json(c.op) + ",\"bytes\":" + std::to_string(bytes) +
                      ",\"failed\":" + (failed ? "true" : "false");
    for (int p = 0; p < PHASE_COUNT; p++) {
        out += std::string(",\"") + kPhase[p] + "\":{\"wait\":" + number(c.ns[p][K_WAIT] / 1000.0) +
               ",\"primitive\":" + number(c.ns[p][K_PRIMITIVE] / 1000.0) +
               ",\"call\":" + number(c.ns[p][K_CALL] / 1000.0) + "}";
    }
    out += ",\"calls\":{";
    bool first = true;
    for (size_t i = 0; i < c.calls.size(); i++) {
        if (c.calls[i]) {
            out += (first ? "" : ",") + json(s.functions[i].name) + ":" +
                   count_and_cost(c.calls[i], s.functions[i].cost_ns);
            first = false;
        }
    }
    out += "},\"primitives\":{";
    first = true;
    for (int p = 0; p < P_COUNT; p++) {
        if (c.primitives[p]) {
            out += (first ? "" : ",") + json(kPrimitiveName[p]) + ":" +
                   count_and_cost(c.primitives[p], s.primitive_ns[p]);
            first = false;
        }
    }
    out += "}}";
    s.done += (s.done.empty() ? "" : ",") + out;
}

std::string statistics() {
    State& s = state();
    const McuCosts& c = costs();
    return std::string("{\"mcu\":") + json(c.name) + ",\"cpu\":" + json(c.cpu) +
           ",\"calibrated\":" + (c.calibrated ? "true" : "false") + ",\"source\":" + json(c.source) +
           ",\"problem\":" + json(s.problem) + ",\"commands\":[" + s.done + "]}";
}

const McuCosts& costs() {
    return kMcu;
}

}  // namespace perf
}  // namespace firestarter
}  // namespace ds

/* The hooks of -finstrument-functions. This file is not instrumented. */
extern "C" {

void __cyg_profile_func_enter(void* fn, void* site) {
    (void)site;
    using namespace ds::firestarter::perf;
    State& s = state();
    if (!s.active) {
        return;
    }
    Slot& slot = s.slots[((uintptr_t)fn >> 4) & (kSlots - 1)];
    if (slot.fn != fn) {
        slot.fn = fn;
        slot.index = function_index(s, fn);
        slot.cost_ns = s.functions[slot.index].cost_ns;
    }
    if (s.phase == PHASE_TRANSFER) {
        if (slot.index >= s.command.calls.size()) {
            s.command.calls.resize(s.functions.size(), 0);
        }
        s.command.calls[slot.index]++;
    }
    if (slot.cost_ns != kNoCost) {
        add(s, K_CALL, (uint64_t)slot.cost_ns);
    }
}

void __cyg_profile_func_exit(void* fn, void* site) {
    (void)fn;
    (void)site;
}

}  // extern "C"
