/* A part that records what the socket gives it, and the pinouts to put it in
 * the socket. */

#pragma once

#include <vector>

#include "../socket/socket.h"

namespace ds {

struct Spy : public Chip {
    std::vector<Pins> seen;
    int reads = 0;
    int strobes = 0;
    uint32_t s_address = 0; /* the arguments of the last strobe() */
    uint8_t s_data = 0;
    bool s_we_low = false;
    uint64_t s_start = 0, s_end = 0;
    uint8_t hv_pins = 0;
    uint8_t vpp_at = 0; /* the DIP pin of VPP; 0: none */

    explicit Spy(uint8_t vpp_dip_pin = 0) : vpp_at(vpp_dip_pin) {}
    uint8_t read(uint32_t, uint64_t) override {
        reads++;
        return 0x5A;
    }
    void pins(const Pins& p, uint64_t) override { seen.push_back(p); }
    void strobe(uint32_t address, uint8_t data, bool we_low, uint64_t start_us, uint64_t end_us) override {
        strobes++;
        s_address = address;
        s_data = data;
        s_we_low = we_low;
        s_start = start_us;
        s_end = end_us;
    }
    uint8_t high_voltage_pins() const override { return hv_pins; }
    uint8_t vpp_pin(uint8_t) const override { return vpp_at; }
};

}  // namespace ds
