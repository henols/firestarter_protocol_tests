/*
 * Declarations that the firmware options of a timed build need. The firmware
 * declares these functions only in the platform branch of rurp_platform.h,
 * which a host build does not use. Each timed build includes this file
 * first (-include), in the C and the C++ sources.
 */

#pragma once

#include <stdint.h>

#if defined(RURP_HAS_LATCH_WRITE)
#ifdef __cplusplus
extern "C" {
#endif
void rurp_latch_write(uint8_t reg, uint8_t data);
#ifdef __cplusplus
}
#endif
#endif
