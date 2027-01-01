/*
 * The calibration program of a timed build. It runs the calls that were
 * measured on the bench, 1000 times each, and prints the simulated time of
 * one call next to the bench time of the board (mcu/<board>.h). The bench
 * times are net: the cost of the measurement loop is not in them. The
 * simulated loop costs nothing, so the two compare directly.
 *
 * The handle is the one of a write on SST39SF040 (protocol 0x06, rows.h), on
 * the rev2.2-2.3 profile. The part in the socket reads FFh.
 *
 *   perf_calibrate_<board> [--tree]
 *
 * --tree also prints the functions and primitives of each measurement with
 * their counts, to find the self cost of a function.
 */

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include <functional>
#include <string>
#include <vector>

#include "firestarter.h"
#include "flash_utils.h"
#include "memory.h"
#include "memory_utils.h"
#include "rurp_pinout.h"
#include "rurp_shield.h"

#include "../../harness/programmer.h"
#include "../../socket/socket.h"
#include "perf.h"

/* memory.cpp of the firmware defines these, and no header declares them. */
uint8_t memory_get_data(firestarter_handle_t* handle, uint32_t address);
void memory_set_control_register(firestarter_handle_t* handle, rurp_register_t bit, bool state);

namespace ds {
namespace firestarter {
firestarter_handle_t* calibration_handle(const std::string& chip, Operation op, Board& board);
}  // namespace firestarter
}  // namespace ds

namespace {

/* A 32-pin part with the JEDEC flash pinout that drives FFh on a read. */
class BlankPart : public ds::Chip {
public:
    uint8_t read(uint32_t, uint64_t) override { return 0xFF; }
};

ds::Pinout blank_pinout() {
    return {"a 32-pin JEDEC flash pinout", 32,
            {"A18", "A16", "A15", "A12", "A7", "A6", "A5", "A4", "A3",  "A2",  "A1",  "A0",  "DQ0", "DQ1", "DQ2", "GND",
             "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "CE", "A10", "OE", "A11", "A9", "A8", "A13", "A14", "A17", "WE", "VCC"},
            0};
}

const int kCalls = 1000;

struct Measurement {
    const char* call;
    std::function<void(int)> run;
};

}  // namespace

int main(int argc, char** argv) {
    const bool tree = argc > 1 && strcmp(argv[1], "--tree") == 0;
    using namespace ds;
    namespace perf = ds::firestarter::perf;
    BlankPart part;
    Board& board = *programmer().boards()[2];
    attach(part, blank_pinout(), board);
    firestarter_handle_t* h = firestarter::calibration_handle("SST39SF040", OP_WRITE, board);
    if (!h || h->response_code == RESPONSE_CODE_ERROR) {
        fprintf(stderr, "calibrate: no handle for SST39SF040\n");
        return 2;
    }
    byte_flip_t command[FLASH_COMMAND_MAX_LEN];
    const std::vector<Measurement> measurements = {
        {"RURP_MICROS", [](int) { (void)micros(); }},
        {"ce_pulse", [](int) { rurp_chip_enable(); rurp_chip_disable(); }},
        {"rurp_write_to_register", [](int i) { rurp_write_to_register(LEAST_SIGNIFICANT_BYTE, i & 1 ? 0x55 : 0xAA); }},
        {"rurp_set_data_output", [](int) { rurp_set_data_output(); }},
        {"RURP_DELAY_US_1", [](int) { delayMicroseconds(1); }},
        {"mem_util_remap_address_bus", [h](int i) { (void)mem_util_remap_address_bus(h, i & 1 ? 0x5555 : 0x2AAA, WRITE_FLAG); }},
        {"mem_util_set_address", [h](int i) { mem_util_set_address(h, i & 1 ? 0x5555 : 0x2AAA); }},
        {"memory_get_data", [h](int) { (void)memory_get_data(h, 0x1234); }},
        {"memory_set_control_register", [h](int i) { memory_set_control_register(h, CTRL_READ_WRITE, i & 1); }},
        {"rurp_watchdog_reset", [](int) { rurp_watchdog_reset(); }},
        {"flash_util_load_command_P", [h, &command](int) { (void)flash_util_load_command_P(h, command, FLASH_ENABLE_WRITE, 3); }},
    };

    const perf::McuCosts& costs = perf::costs();
    printf("%s (%s), %s\n", costs.name, costs.cpu, costs.calibrated ? "calibrated" : "uncalibrated");
    printf("%-30s %10s %10s %10s\n", "call", "bench us", "sim us", "sim-bench");
    for (const Measurement& m : measurements) {
        perf::reset_test();
        perf::begin_command("calibrate");
        m.run(-1); /* the first call fills the caches of the firmware */
        perf::phase(perf::PHASE_TRANSFER);
        const uint64_t start = now_us();
        for (int i = 0; i < kCalls; i++) {
            m.run(i);
        }
        const double sim = (double)(now_us() - start) / kCalls;
        perf::end_command(0, false);
        double bench = -1;
        for (size_t i = 0; i < costs.bench_count; i++) {
            if (strcmp(costs.bench[i].call, m.call) == 0) {
                bench = costs.bench[i].us;
            }
        }
        if (bench < 0) {
            printf("%-30s %10s %10.2f %10s\n", m.call, "-", sim, "-");
        } else {
            printf("%-30s %10.2f %10.2f %+10.2f\n", m.call, bench, sim, sim - bench);
        }
        if (tree) {
            printf("  %s\n", perf::statistics().c_str());
        }
    }
    detach();
    return 0;
}
