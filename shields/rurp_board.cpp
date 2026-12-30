/* The RURP shield (see rurp_board.h). */

#include "rurp_board.h"

#include <stdio.h>

#include "../socket/socket.h"

namespace ds {

RurpBoard::RurpBoard(const ShieldMap& map) : map_(map) {
    for (int value = 0; value < 256; value++) {
        lsb_pins_[value] = msb_pins_[value] = control_pins_[value] = 0;
        for (int pin = 1; pin <= 32; pin++) {
            const uint8_t line = kSocketLine[pin];
            const uint64_t bit = SocketLevels::pin_bit(pin);
            if (line < 8 && ((value >> line) & 1)) {
                lsb_pins_[value] |= bit;
            }
            if (line >= 8 && line < 16 && ((value >> (line - 8)) & 1)) {
                msb_pins_[value] |= bit;
            }
            const uint8_t control = line == 16 ? map.line16 : line == 20 ? map.line20 : line == 21 ? map.line21
                                  : line == 22 ? map.line22 : 0;
            if (value & control) {
                control_pins_[value] |= bit;
            }
        }
    }
}

std::string RurpBoard::connect(const PartInfo& part) {
    package_ = part.pinout->pins;
    vpp_pin_ = part.vpp_socket_pin;
    vpp_route_ = vpp_route(map_, vpp_pin_);
    if (vpp_pin_ && !vpp_route_) {
        char text[160];
        snprintf(text, sizeof text, "no route of %s brings VPP to socket pin %u, the VPP pin of the part", map_.name,
                 (unsigned)vpp_pin_);
        return text;
    }
    vpp_mv_ = 0;
    data_ = lsb_ = msb_ = control_ = enabled_ = 0;
    data_driven_ = false;
    ce_high_ = oe_high_ = true;
    return "";
}

std::string RurpBoard::limit(const std::string& rule) const {
    /* The identifier of a 32-pin EPROM needs VCC on VPP and VID on A9. On
     * Rev 2.x, line 21 of socket pin 1 is Q3, the switch of the rail: pin 1
     * is at a logic high only while the rail is off. */
    if (rule == "id_vpp" && vpp_route_ == kQ3P1Vpp && p1_pin_line(vpp_pin_) == 21 && map_.line21 == kQ3P1Vpp) {
        return "socket pin 1 of the shield cannot be at VCC while A9 has a high voltage";
    }
    /* MARGIN MODE needs VPP on the VPP pin and VID on A9 at the same time.
     * Q1 (A9) and the VPP routes take the same rail, so the two pins get one
     * voltage. The VPP range and the VID range of the parts with MARGIN MODE
     * touch at one value only, so no rail voltage is correct for both pins. */
    if (rule == "margin") {
        return "A9 and the VPP pin get the same rail, and no one voltage is in the VPP range and the VID range";
    }
    return "";
}

/* VPP, or VPE used as VPP: the part gets its high voltage. With the regulator
 * off, +5 V feeds the rail through L1 and D1. */
void RurpBoard::put_rail(SocketLevels* s, uint8_t pin) const {
    (regulator_on() ? s->high_voltage : s->fed) |= SocketLevels::pin_bit(pin);
}

SocketLevels RurpBoard::levels() const {
    SocketLevels s;
    s.high = lsb_pins_[lsb_] | msb_pins_[msb_] | control_pins_[control_];
    s.set(22, ce_high_);
    s.set(24, oe_high_);
    s.set(32, true);
    /* The VCC pin of a 24-pin part is socket pin 28, of a 28-pin part socket
     * pin 30. On Rev 0/1 a jumper gives it +5 V. On Rev 2.x it follows its bus
     * line (P28, P30). */
    if (!map_.switched_vcc && package_ != 32) {
        s.set(package_ == 24 ? 28 : 30, true);
    }
    if (control_ & kQ1A9Vpp) {
        put_rail(&s, 26);
    }
    if (control_ & kQ2VpeOe) {
        put_rail(&s, 24);
    }
    /* The P1 node: a jumper connects it only to the VPP pin of the part. */
    if ((control_ & kQ3P1Vpp) && vpp_route_ == kQ3P1Vpp) {
        put_rail(&s, vpp_pin_);
    }
    s.data = data_;
    s.data_driven = data_driven_;
    return s;
}

uint16_t RurpBoard::measure_rail_mv() const {
    return regulator_on() && vpp_mv_ ? vpp_mv_ : 5000;
}

/* A transparent latch copies the data bus. */
void RurpBoard::follow_bus() {
    if (enabled_ & LATCH_LSB) {
        lsb_ = data_;
    }
    if (enabled_ & LATCH_MSB) {
        msb_ = data_;
    }
    if (enabled_ & LATCH_CONTROL) {
        control_ = data_;
    }
}

void RurpBoard::drive_data(uint8_t byte) {
    data_ = byte;
    data_driven_ = true;
    follow_bus();
    board_changed();
}

void RurpBoard::drive_data_last() {
    data_driven_ = true;
    board_changed();
}

void RurpBoard::release_data() {
    data_driven_ = false;
    board_changed();
}

void RurpBoard::latch_enable(uint8_t latch, bool high) {
    if (high) {
        enabled_ |= latch;
        follow_bus();
    } else {
        enabled_ &= (uint8_t)~latch;
    }
    board_changed();
}

void RurpBoard::set_ce(bool high) {
    ce_high_ = high;
    board_changed();
}

void RurpBoard::set_oe(bool high) {
    oe_high_ = high;
    board_changed();
}

}  // namespace ds
