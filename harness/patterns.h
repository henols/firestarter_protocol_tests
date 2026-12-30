/* The test data of the operations. */

#pragma once

#include <stdint.h>

namespace ds {

/* The byte at offset i of a write. */
inline uint8_t pattern(uint32_t i) {
    return (uint8_t)(i * 97u + 1u);
}

/* A byte for each address. Each address bit changes many bits of the hash, so
 * a stuck, open or swapped address line gives wrong data. */
inline uint8_t address_pattern(uint32_t address) {
    return (uint8_t)((address * 2654435761u) >> 24);
}

}  // namespace ds
