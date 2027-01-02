/*
 * The costs of the Uno board with an ATmega328PB at 8 MHz (uno328pb).
 * UNCALIBRATED: no bench measurement exists yet. The values are in CPU
 * cycles.
 *
 * Source: the cycle counts of an AVR instruction simulator that ran the real
 * ELF of the firmware (firmware-optimization-report.md of firestarter_fw,
 * class SIM): the read loop of a 27C512-class part (protocol 0x07): 431.0
 * cycles per byte; the write loop of a 28-pin SRAM (protocol 0x28): 411.0
 * cycles per byte; both with the explicit delays and without the serial
 * transfer.
 *
 * Method: the firmware code is the same as on the Uno (uno.h), so the cycles
 * are those of uno.h times one factor. The factor 1.114 is the least-squares
 * fit of the two loops to the simulator totals (read +1.4 %, write -1.6 %).
 * The delays keep their nominal time, and their calls cost nothing.
 *
 * The serial port is a UART at 250000 baud that shares the data bus
 * (SERIAL_ON_IO): a byte takes 10 bit times, 40 us.
 */

#pragma once

#include <iterator>

#include "../perf.h"

namespace ds {
namespace firestarter {
namespace perf {
namespace {

constexpr double cycles(double n) {
    return n * 1.114 / 8.0;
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

const McuCosts kMcu = {"uno328pb",
                       "ATmega328PB, 8 MHz",
                       false,
                       "the uno table scaled to the AVR simulator cycle counts of two loops; no bench measurement",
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
