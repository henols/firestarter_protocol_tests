/*
 * The costs of the MicroPetal board: PY32F071 (Cortex-M0+), 48 MHz.
 *
 * Source: bench measurements on a MicroPetal with a dev-tools build of the
 * firmware (kBench, and a probe of a whole write).
 *   - The calls of kBench: 1000 calls each, us per call, net of the loop.
 *   - The whole-write probe: SST39SF040, protocol 0x06, the first 4096-byte
 *     chunk (from address 0), timed with RURP_MICROS() in the handler.
 *     143 us per byte: 90.5 us for the four write cycles, 48.5 us for the
 *     DQ7 polls, exactly 2 polls per byte.
 *
 * Method: the self costs are a non-negative least-squares fit to the kBench
 * rows (weight 1) and to the two parts of the probe (weight 2). The call
 * counts of each row come from this timed build (calibrate.cpp --tree, and
 * the trace of one byte of a 0x06 write from address 0, with the three
 * RURP_MICROS() reads of the probe). A weak prior (weight 0.1) holds
 * each cost that no row measures alone. The fit leaves out one row,
 * RURP_DELAY_US_1 (0.42 us): it is less than the delay of 1 us itself. The
 * delay stays at its nominal time, and its call costs nothing.
 * The bench rows do not agree with a sum of self costs: ce_pulse (3.69 us,
 * the same value as RURP_MICROS) is more than the GPIO writes of the board
 * code can take, and mem_util_set_address (1.88 us, two latch writes) is less
 * than two rurp_write_to_register rows (1.63 us each). The fit spreads these
 * differences. The residuals of the fit, in us: ce_pulse -1.6,
 * memory_get_data +0.7, rurp_set_data_output -0.6,
 * mem_util_remap_address_bus -0.6, rurp_write_to_register -0.5,
 * mem_util_set_address +0.3, all others below 0.1. ./ptest calibrate shows
 * the rows again. No row measures remap_high_bits(): it has its prior.
 *
 * A control-register write goes through rurp_map_ctrl_reg_for_hardware_revision(),
 * and memory_set_control_register() measures 15.72 us. The fit therefore puts
 * most of that time on those two functions. Above 64 KiB, A16 to A18 are in
 * the control register, so a write there has more control-register writes
 * and costs more per byte than the probe.
 *
 * The functions under "generic" have no measurement of their own. They get
 * one fitted self cost: that of the handler functions of the probe.
 */

#pragma once

#include "../perf.h"

namespace ds {
namespace firestarter {
namespace perf {
namespace {

const PrimitiveCost kPrimitives[] = {
    {P_MICROS, 3.70},
    {P_MILLIS, 1.21},
    {P_CE, 1.04},
    {P_OE, 1.04},
    {P_DATA_OUTPUT, 1.85},
    {P_DATA_INPUT, 1.85},
    {P_DATA_WRITE, 1.52},
    {P_DATA_READ, 0.0},
    {P_LATCH_WRITE, 0.33},
    {P_WATCHDOG, 2.19},
    {P_HOST_GONE, 1.03},
    {P_DELAY_US, 0.0},
    {P_DELAY_MS, 0.0},
};

const CallCost kCalls[] = {
    /* The control helpers of rurp_shield.h: static inline. */
    {"rurp_chip_input", 0.0},
    {"rurp_chip_output", 0.0},
    {"rurp_chip_enable", 0.0},
    {"rurp_chip_disable", 0.0},
    {"rurp_set_chip_output", 0.0},
    {"rurp_set_chip_enable", 0.0},
    /* Small getters: the fit gives them no time. */
    {"rurp_read_from_register", 0.0},
    {"mem_util_calculate_lsb_register", 0.0},
    {"mem_util_calculate_msb_register", 0.0},
    {"mem_util_calculate_top_address_register", 0.0},
    {"rurp_get_hardware_revision", 0.0},
    {"flash_util_copy_P", 0.0},
    {"mem_util_split_delay", 0.0},
    {"fs_timeout_expired", 0.0},
    {"crc8_ccitt", 0.0},
    /* The fitted functions. */
    {"rurp_write_to_register", 0.0},
    {"rurp_internal_write_to_register", 0.76},
    {"rurp_map_ctrl_reg_for_hardware_revision", 7.36},
    {"memory_set_control_register", 7.20},
    {"mem_util_remap_address_bus", 1.91},
    {"remap_high_bits", 1.00},
    {"mem_util_set_address", 0.0},
    {"mem_util_set_address_full", 0.0},
    {"memory_get_data", 0.0},
    {"flash_util_load_command_P", 0.86},
    /* Generic: the fitted self cost of a handler function. */
    {"flash_util_byte_flipping_P", 2.79},
    {"flash_util_byte_flipping", 2.79},
    {"fu_flash_flip_data", 2.79},
    {"memory_set_data", 2.79},
    {"mem_util_delay_us", 2.79},
    {"flash_util_wait_program", 2.79},
    {"flash_util_wait_ready", 2.79},
    {"eeprom28c_wait_for_page_write", 2.79},
    {"eprom_internal_program_pulse", 2.79},
    {"eprom_internal_set_control_register", 2.79},
    {"flash_intel_poll_sr", 2.79},
    {"mem_util_verify_buffer", 2.79},
};

const BenchCall kBench[] = {
    {"RURP_MICROS", 3.69},
    {"ce_pulse", 3.69},
    {"rurp_write_to_register", 1.63},
    {"rurp_set_data_output", 2.49},
    {"RURP_DELAY_US_1", 0.42},
    {"mem_util_remap_address_bus", 2.55},
    {"mem_util_set_address", 1.88},
    {"memory_get_data", 10.30},
    {"memory_set_control_register", 15.72},
    {"rurp_watchdog_reset", 2.18},
    {"flash_util_load_command_P", 0.86},
};

const McuCosts kMcu = {"micropetal",
                       "PY32F071, Cortex-M0+, 48 MHz",
                       true,
                       "bench, dev-tools build: 1000-call loops and a whole 0x06 write, least-squares fit",
                       kPrimitives,
                       sizeof kPrimitives / sizeof kPrimitives[0],
                       kCalls,
                       sizeof kCalls / sizeof kCalls[0],
                       kBench,
                       sizeof kBench / sizeof kBench[0]};

}  // namespace
}  // namespace perf
}  // namespace firestarter
}  // namespace ds
