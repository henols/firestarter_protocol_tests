/*
 * The simulated time of the firmware on one MCU board: a cost for each board
 * primitive and a cost for each firmware call. A timed build (PTEST_PERF)
 * adds the costs to the virtual clock, so a poll loop sees the time that the
 * code takes. The normal build has no costs: PERF_CHARGE() is empty there.
 *
 * The result is a statistic for the report. It never changes the state of a
 * test: the states come only from the normal build.
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

namespace ds {
namespace firestarter {
namespace perf {

/* The board functions that the adapter supplies. Each one that runs adds the
 * cost of its table entry. */
enum Primitive {
    P_DATA_WRITE,         /* rurp_write_data_buffer(): a byte on D0..D7 */
    P_DATA_OUTPUT,        /* rurp_set_data_output() */
    P_DATA_INPUT,         /* rurp_set_data_input() */
    P_DATA_READ,          /* rurp_read_data_buffer(), without the time of the socket */
    P_LATCH_ENABLE,       /* rurp_set_control_pin() on a latch-enable pin */
    P_CE,                 /* rurp_set_control_pin(CHIP_ENABLE) */
    P_OE,                 /* rurp_set_control_pin(OUTPUT_ENABLE) */
    P_LATCH_WRITE,        /* rurp_latch_write(): a whole latch write in board code */
    P_MICROS,             /* RURP_MICROS() */
    P_MILLIS,             /* RURP_MILLIS() */
    P_WATCHDOG,           /* rurp_watchdog_reset() */
    P_HOST_GONE,          /* rurp_serial_port_host_gone() */
    P_VOLTAGE,            /* rurp_read_voltage_mv(): an ADC measurement */
    P_SERIAL_WRITE,       /* one write call to the serial port */
    P_SERIAL_BYTE,        /* each byte of a serial write */
    P_SERIAL_READ,        /* one read, peek or available call of the serial port */
    P_PROGRAMMER_MODE,    /* rurp_set_programmer_mode(): the UART leaves the data bus */
    P_COMMUNICATION_MODE, /* rurp_set_communication_mode(): the UART gets the data bus */
    P_COUNT
};

struct PrimitiveCost {
    Primitive primitive;
    double us;
};

/* The cost of one call of a firmware function, without the functions and
 * primitives that it calls (its self cost). 0 is a valid cost: the function
 * is inlined on that board. */
struct CallCost {
    const char* function;
    double us;
};

/* One bench measurement of a board: the time of one call, with everything
 * that it calls. The calibration program (calibrate.cpp) runs the same call
 * and compares. */
struct BenchCall {
    const char* call; /* the name of the measurement in calibrate.cpp */
    double us;
};

/* The costs of one MCU board. A primitive or a function that runs and has no
 * entry costs nothing, and the report lists it. */
struct McuCosts {
    const char* name;
    const char* cpu;
    bool calibrated;    /* false: the values are estimates, not bench measurements */
    const char* source; /* where the values come from */
    const PrimitiveCost* primitives;
    size_t primitive_count;
    const CallCost* calls;
    size_t call_count;
    const BenchCall* bench;
    size_t bench_count;
};

/* The table of this build (PTEST_MCU). */
const McuCosts& costs();

/* The parts of a command. */
enum Phase {
    PHASE_SETUP,    /* configure_memory() and the INIT step */
    PHASE_TRANSFER, /* the MAIN steps of a write, the passes of a read */
    PHASE_END,      /* the END step, and the reset of the shield */
    PHASE_COUNT
};

#if PTEST_PERF

void charge(Primitive p, uint32_t count = 1);

/* Before each test. */
void reset_test();

/* The explicit waits of a phase are the clock change less the charged
 * costs: the delays of the firmware, and the time of the data reads. */
void begin_command(const char* operation);
void phase(Phase p);
void end_command(uint32_t bytes, bool failed);

/* The JSON object of the test that ran. */
std::string statistics();

#define PERF_CHARGE(p) ::ds::firestarter::perf::charge(::ds::firestarter::perf::p)
#define PERF_CHARGE_N(p, n) ::ds::firestarter::perf::charge(::ds::firestarter::perf::p, (uint32_t)(n))
#define PERF_RESET() ::ds::firestarter::perf::reset_test()
#define PERF_BEGIN(operation) ::ds::firestarter::perf::begin_command(operation)
#define PERF_PHASE(p) ::ds::firestarter::perf::phase(::ds::firestarter::perf::p)
#define PERF_END(bytes, failed) ::ds::firestarter::perf::end_command((uint32_t)(bytes), (failed))

#else

#define PERF_CHARGE(p) ((void)0)
#define PERF_CHARGE_N(p, n) ((void)0)
#define PERF_RESET() ((void)0)
#define PERF_BEGIN(operation) ((void)0)
#define PERF_PHASE(p) ((void)0)
#define PERF_END(bytes, failed) ((void)0)

#endif

}  // namespace perf
}  // namespace firestarter
}  // namespace ds
