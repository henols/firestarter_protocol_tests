/*
 * The costs of the Uno board: ATmega328P, 16 MHz. UNCALIBRATED: no bench
 * measurement exists yet. The values are in CPU cycles.
 *
 * Source: the cycle counts of an AVR instruction simulator that ran the real
 * ELF of the firmware (firmware-optimization-report.md of firestarter_fw,
 * class SIM):
 *   - the read loop of a 27C512-class part (protocol 0x07, straight bus,
 *     default read strobe): 435.9 cycles per byte;
 *   - the write loop of a 28-pin SRAM (protocol 0x28): 398.9 cycles per byte;
 *   - both with the explicit delays and without the serial transfer;
 *   - the profile of the read loop (exclusive cycles per byte): address remap
 *     132, set_address 90 less the 25 of its fast path, register write 50.
 *
 * Method: the profile gives the remap (132), the fast path of the address
 * write with its getters (65) and one latch write (50). The /CE and /OE
 * helpers are always_inline on this board: one SBI or CBI (2 cycles). The
 * rest of each loop goes to memory_get_data() and memory_set_data(), so that
 * the timed run of the two loops gives the simulator totals. The delays keep
 * their nominal time, as in the simulator totals, and their calls cost
 * nothing. The other functions are estimates from their code.
 *
 * The serial port is a UART at 250000 baud that shares the data bus
 * (SERIAL_ON_IO): a byte takes 10 bit times, 40 us, and the firmware sends
 * a chunk after it reads it.
 */

#pragma once

#include <iterator>

#include "../perf.h"

namespace ds {
namespace firestarter {
namespace perf {
namespace {

constexpr double cycles(double n) {
    return n / 16.0;
}

const PrimitiveCost kPrimitives[] = {
#include "atmega328_primitives.inc"
};

const CallCost kCalls[] = {
    /* The control helpers of rurp_shield.h: always_inline on this board. */
    {"rurp_chip_input", 0.0},
    {"rurp_chip_output", 0.0},
    {"rurp_chip_enable", 0.0},
    {"rurp_chip_disable", 0.0},
    {"rurp_set_chip_output", 0.0},
    {"rurp_set_chip_enable", 0.0},
#include "avr_calls.inc"
};

const McuCosts kMcu = {"uno",
                       "ATmega328P, 16 MHz",
                       false,
                       "AVR simulator cycle counts of two loops and a profile; no bench measurement",
                       kPrimitives,
                       std::size(kPrimitives),
                       kCalls,
                       std::size(kCalls),
                       nullptr,
                       0};

}  // namespace
}  // namespace perf
}  // namespace firestarter
}  // namespace ds
