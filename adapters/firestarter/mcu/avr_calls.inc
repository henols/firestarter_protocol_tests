/*
 * The call costs that the AVR boards share, in CPU cycles: the firmware code
 * is the same on each. The board file defines cycles() for its clock, and
 * includes this file in its kCalls after its own entries.
 */

    /* From the profile of the Uno. */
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
