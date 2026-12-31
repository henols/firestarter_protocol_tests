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
    route_reported_ = false;
    violations_.clear();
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
    /* Only /CE (socket pin 22) and /OE (socket pin 24) are direct pins. /PGM
     * is a Q output of a 74HC573 latch: U3 (socket pin 29, bus line 14) or U4
     * (socket pin 31, bus line 22). To change /PGM, the firmware drives the
     * new latch byte on D0..D7 and strobes the latch. The address or the
     * control state sets that byte, not the program data. D0..D7 are also
     * the data pins of the part: one net joins the Arduino pin, the D inputs
     * of U2, U3 and U4, and the socket pin (U5 pins 13 to 21). The latch
     * outputs do not drive the data pins. Thus each /PGM edge while /CE is low
     * changes the data pins, and a pulse that must begin or end on /PGM
     * cannot keep tDS and tDH. The schematics of each profile show the net:
     * henols/firestarter_fw document/rurp_schematics_rev1.pdf (Rev 0/1),
     * Memory_Datasheets/07/RURP_Rev2.1.kicad_sch (Rev 2.0/2.1) and
     * Memory_Datasheets/07/RURP_Rev2.3.kicad_sch (Rev 2.2/2.3). Only the
     * Rev 2.x netlists show U3 Q6 on socket pin 29. The Rev 0/1 schematic does
     * not show that link, so the U3 route on Rev 0/1 is inferred. The chip
     * gives other keys to two pulse kinds, and they are not limits:
     * - tCES_overlap: a pulse of an overlap part. A firmware can begin it on
     *   /CE, with /PGM already low before /CE falls. Then /PGM does not change
     *   while /CE is low, and the latch byte does not touch the data pins.
     * - tCES_pins_any: an erase pulse with the address and data pins at X. The
     *   data pins are don't-care in that row, so the chip does not check tDS,
     *   and a firmware can begin the pulse on /PGM. */
    if (rule == "tCES") {
        return "/PGM is a latch output: to change it, the firmware drives the latch byte on D0..D7, "
               "which are also the data pins of the part, so no pulse can begin or end on /PGM "
               "with /CE low and keep tDS and tDH";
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

/* The route of the rail to the VPP pin of the part. Q0 (VPE_TO_VPP) puts
 * 270k in parallel with the upper resistor of the feedback divider of the
 * regulator (Memory_Datasheets/07/RURP_Rev2.1.kicad_sch,
 * Memory_Datasheets/07/RURP_Rev2.3.kicad_sch: "48.8k in parallel with 270k").
 * The VPE-Max note of the same sheets gives the upper resistor at the maximum
 * of the pot: 22k + 50k + 4k7 + 4k7 = 81.4k, for 22.53 V. With Q0 on the
 * maximum is 1.23 V * ((81.4k || 270k) / 4k7 + 1) = 17.6 V. One Rev 2.0
 * shield measured 17.38 V on socket pin 1 (firestarter_app
 * tools/DECODE-NOTES.md, section 10.2). The rule does not check A9 and /OE
 * as a route of VID or VH: only the VPP pin of the part. */
void RurpBoard::check_route() {
    if (route_reported_ || !vpp_pin_ || vpp_mv_ <= kDropRouteMaxMv || !(control_ & kQ0VpeToVpp) ||
        !(levels().high_voltage & SocketLevels::pin_bit(vpp_pin_))) {
        return;
    }
    route_reported_ = true;
    char text[480];
    snprintf(text, sizeof text,
             "socket pin %u, the VPP pin of the part, has the rail with Q0 (VPE_TO_VPP) on: the drop "
             "resistor gives at most %u mV, and the command needs %u mV; the VPP pin gets VPE, with Q0 off "
             "[Memory_Datasheets/07/RURP_Rev2.1.kicad_sch, Memory_Datasheets/07/RURP_Rev2.3.kicad_sch: Q0, "
             "270k, VPE-Max]",
             (unsigned)vpp_pin_, (unsigned)kDropRouteMaxMv, (unsigned)vpp_mv_);
    violations_.push_back(
        Violation{now_us(), "vpp_route", text, cycle_source() ? cycle_source()() : std::vector<std::string>()});
}

std::vector<Violation> RurpBoard::take_violations() {
    std::vector<Violation> taken;
    taken.swap(violations_);
    return taken;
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
    check_route();
    board_changed();
}

void RurpBoard::drive_data_last() {
    data_driven_ = true;
    check_route();
    board_changed();
}

void RurpBoard::release_data() {
    data_driven_ = false;
    check_route();
    board_changed();
}

void RurpBoard::latch_enable(uint8_t latch, bool high) {
    if (high) {
        enabled_ |= latch;
        follow_bus();
    } else {
        enabled_ &= (uint8_t)~latch;
    }
    check_route();
    board_changed();
}

void RurpBoard::set_ce(bool high) {
    ce_high_ = high;
    check_route();
    board_changed();
}

void RurpBoard::set_oe(bool high) {
    oe_high_ = high;
    check_route();
    board_changed();
}

}  // namespace ds
