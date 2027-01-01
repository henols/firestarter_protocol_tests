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

#include "../perf.h"

namespace ds {
namespace firestarter {
namespace perf {
namespace {

constexpr double cycles(double n) {
    return n / 16.0;
}

const PrimitiveCost kPrimitives[] = {
    {P_CE, cycles(2)},
    {P_OE, cycles(2)},
    {P_LATCH_ENABLE, cycles(8)},
    {P_DATA_WRITE, cycles(12)},
    {P_DATA_OUTPUT, cycles(8)},
    {P_DATA_INPUT, cycles(8)},
    {P_DATA_READ, cycles(12)},
    {P_MICROS, cycles(45)},
    {P_MILLIS, cycles(25)},
    {P_DELAY_US, 0.0},
    {P_DELAY_MS, 0.0},
    {P_WATCHDOG, cycles(6)},
    {P_HOST_GONE, cycles(6)},
    {P_SERIAL_WRITE, cycles(30)},
    {P_SERIAL_BYTE, 40.0},
    {P_SERIAL_READ, cycles(30)},
};

const CallCost kCalls[] = {
    /* The control helpers of rurp_shield.h: always_inline on this board. */
    {"rurp_chip_input", 0.0},
    {"rurp_chip_output", 0.0},
    {"rurp_chip_enable", 0.0},
    {"rurp_chip_disable", 0.0},
    {"rurp_set_chip_output", 0.0},
    {"rurp_set_chip_enable", 0.0},
    /* From the profile. */
    {"mem_util_remap_address_bus", cycles(132)},
    {"mem_util_set_address", cycles(47)},
    {"rurp_read_from_register", cycles(6)},
    {"mem_util_calculate_lsb_register", cycles(6)},
    {"rurp_write_to_register", cycles(10)},
    {"rurp_internal_write_to_register", cycles(12)},
    /* The rest of the two loops of the simulator. */
    {"memory_get_data", cycles(79)},
    {"memory_set_data", cycles(40)},
    {"mem_util_delay_us", cycles(10)},
    {"mem_util_split_delay", cycles(20)},
    /* Estimates from the code. A handler function without its own estimate: 40 cycles. */
    {"mem_util_calculate_msb_register", cycles(6)},
    {"mem_util_calculate_top_address_register", cycles(30)},
    {"mem_util_set_address_full", cycles(40)},
    {"remap_high_bits", cycles(150)},
    {"rurp_get_hardware_revision", cycles(6)},
    {"rurp_map_ctrl_reg_for_hardware_revision", cycles(20)},
    {"memory_set_control_register", cycles(20)},
    {"flash_util_load_command_P", cycles(30)},
    {"flash_util_copy_P", cycles(90)},
    {"fs_timeout_expired", cycles(6)},
    {"crc8_ccitt", cycles(12)},
    {"flash_util_byte_flipping_P", cycles(40)},
    {"flash_util_byte_flipping", cycles(40)},
    {"fu_flash_flip_data", cycles(40)},
    {"flash_util_wait_program", cycles(40)},
    {"flash_util_wait_ready", cycles(40)},
    {"eeprom28c_wait_for_page_write", cycles(40)},
    {"eprom_internal_program_pulse", cycles(40)},
    {"eprom_internal_set_control_register", cycles(40)},
    {"flash_intel_poll_sr", cycles(40)},
    {"mem_util_verify_buffer", cycles(40)},
};

/* No bench measurement of this board. */
const BenchCall kBench[] = {
    {"", 0.0},
};

const McuCosts kMcu = {"uno",
                       "ATmega328P, 16 MHz",
                       false,
                       "AVR simulator cycle counts of two loops and a profile; no bench measurement",
                       kPrimitives,
                       sizeof kPrimitives / sizeof kPrimitives[0],
                       kCalls,
                       sizeof kCalls / sizeof kCalls[0],
                       kBench,
                       0};

}  // namespace
}  // namespace perf
}  // namespace firestarter
}  // namespace ds
