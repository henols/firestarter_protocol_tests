/*
 * The shield register code of the firmware. rurp_register_utils.h defines
 * its functions and variables, so exactly one file includes it. It is a file
 * of its own so that a timed build can instrument it with the firmware
 * sources (perf.h).
 */

#include "rurp_register_utils.h"

/* The state of the shadow registers after a power-on. */
void fw_registers_reset() {
    lsb_address = 0;
    msb_address = 0;
    control_register = 0;
    regulator_off_ms = 0;
}
