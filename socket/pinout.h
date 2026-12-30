/*
 * The DIP pinout of a part, as its datasheet draws it. With
 * the bus line of each socket pin it gives the bus line of each
 * pin of the part. part_bus() gives the bus that wires a model to the
 * socket as its datasheet shows. A test attaches the model with it and gives
 * the firmware the row: a wrong row then gives wrong data in the read and
 * write tests.
 *
 * The pinouts (PINOUT_<id>()) are in pinouts.h. The bus line of each socket
 * pin (kSocketLine) is in socket/bus_map.h.
 *
 * Pinout::pin[n - 1] is DIP pin n. A name holds one or more tokens joined by
 * "/", as the datasheet prints the pin (for example "OE/VPP" or "CE/PGM"):
 *   A<n>   address input n          DQ<n>  data I/O n
 *   CE     the active-low chip enable (also /CS, /CS1, /E)
 *   OE     the active-low output enable (also /G)
 *   PD     the TI power-down input (PD/PGM of the TMS2516): high powers the
 *          part down, so it selects the part as /CE does (TMS2516.pdf p.2)
 *   CS     the TI /CS of the TMS2516: VIH disables the outputs, as /OE
 *          does (TMS2516.pdf p.2 mode table, "Output Disable")
 *   WE     the active-low write enable (also /W, /RW)
 *   PGM    the active-low program input of an EPROM (also /P)
 *   VPP    the program voltage input
 *   CS2    an active-high chip select (also CE2, E2)
 *   RESET  the active-low reset (RESET#, /RP of a NOR part)
 *   RP     the active-low power-down input of an Intel flash (RP#, PWD)
 *   VCC    the supply (also VDD when it is the only supply, as on the
 *          SST and Winbond parts), GND (also VSS), NC, DU (do not use)
 *   Other tokens (RDY, BUSY, IRQ, FT, VBB, VDD, ...) as the datasheet names
 *   them. The check does not drive them. VBB and VDD (when the part has a
 *   VCC too) are supplies that a 5 V programmer does not have.
 */

#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>


namespace ds {

/* The DIP pinout of a part. cite: "file p.N figure". A datasheet with no DIP
 * drawing has cite == nullptr and no pins. */
struct Pinout {
    const char* cite = nullptr;
    uint8_t pins = 0;
    std::vector<std::string> pin; /* pin[n - 1]: the name of DIP pin n */
    /* The bytes that the address pins reach, when a page register selects
     * the rest of the part (27011: 16 KB pages). 0: the size of the row. */
    uint32_t window = 0;
};

/* True when the pin name has the token. */
inline bool has_token(const std::string& name, const char* token) {
    size_t start = 0;
    while (start <= name.size()) {
        size_t end = name.find('/', start);
        if (end == std::string::npos) end = name.size();
        if (name.compare(start, end - start, token) == 0) return true;
        start = end + 1;
    }
    return false;
}

/* The number n of a token "<prefix><n>" in the pin name, or -1. */
inline int numbered_token(const std::string& name, const char* prefix) {
    const size_t len = strlen(prefix);
    size_t start = 0;
    while (start <= name.size()) {
        size_t end = name.find('/', start);
        if (end == std::string::npos) end = name.size();
        if (end - start > len && name.compare(start, len, prefix) == 0) {
            int n = 0;
            bool digits = true;
            for (size_t i = start + len; i < end; i++) {
                if (name[i] < '0' || name[i] > '9') digits = false;
                n = n * 10 + (name[i] - '0');
            }
            if (digits) return n;
        }
        start = end + 1;
    }
    return -1;
}

inline int address_bit(const std::string& name) {
    return numbered_token(name, "A");
}

/* The DIP pin that has the token, or 0. */
inline uint8_t pin_with(const Pinout& p, const char* token) {
    for (size_t i = 0; i < p.pin.size(); i++) {
        if (has_token(p.pin[i], token)) return (uint8_t)(i + 1);
    }
    return 0;
}

inline std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const std::string& e : v) s += (s.empty() ? "" : "; ") + e;
    return s;
}

}  // namespace ds
