/*
 * The costs of the Leonardo board: ATmega32U4, 16 MHz. UNCALIBRATED: no
 * bench measurement exists yet. The values are in CPU cycles.
 *
 * Source: the cycle counts of an AVR instruction simulator that ran the real
 * ELF of the firmware (firmware-optimization-report.md of firestarter_fw,
 * class SIM):
 *   - the read loop of a 27C512-class part (protocol 0x07): 775.3 cycles per
 *     byte; the write loop of a 28-pin SRAM (protocol 0x28): 678.4 cycles
 *     per byte; both with the explicit delays and without the serial
 *     transfer;
 *   - rurp_set_control_pin() took 176 cycles per byte of the read loop (7
 *     calls) before the change that writes only the requested bits, and that
 *     change saved 67 cycles per byte: 15.6 cycles per call now.
 *
 * Method: the remap, the address write and the register logic are the same
 * code as on the Uno (uno.h). Each control pin is a call of
 * rurp_set_control_pin() (15.6 cycles), and the /CE and /OE helpers are calls
 * (6 cycles). The data pins are on more than one port. The cost of a data
 * write, and of a data direction change and a data read, comes from the two
 * loops: the timed run of the loops gives the simulator totals. The delays
 * keep their nominal time, and their calls cost nothing.
 *
 * The serial port is USB CDC. Its time for each byte is not known, so the
 * serial primitives have no entry.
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
    {P_CE, cycles(15.6)},
    {P_OE, cycles(15.6)},
    {P_LATCH_ENABLE, cycles(15.6)},
    {P_DATA_WRITE, cycles(105.7)},
    {P_DATA_OUTPUT, cycles(61.2)},
    {P_DATA_INPUT, cycles(61.2)},
    {P_DATA_READ, cycles(61.2)},
    {P_MICROS, cycles(45)},
    {P_MILLIS, cycles(25)},
    {P_WATCHDOG, cycles(6)},
    {P_HOST_GONE, cycles(20)},
};

const CallCost kCalls[] = {
    /* The control helpers of rurp_shield.h: calls on this board. */
    {"rurp_chip_input", cycles(6)},
    {"rurp_chip_output", cycles(6)},
    {"rurp_chip_enable", cycles(6)},
    {"rurp_chip_disable", cycles(6)},
    {"rurp_set_chip_output", cycles(6)},
    {"rurp_set_chip_enable", cycles(6)},
#include "avr_calls.inc"
};

const McuCosts kMcu = {"leonardo",
                       "ATmega32U4, 16 MHz",
                       false,
                       "AVR simulator cycle counts of two loops and the Uno profile; no bench measurement",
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
