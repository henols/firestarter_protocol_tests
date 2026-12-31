/*
 * The RURP shield as a board under the virtual socket: three 74HC573 latches
 * on one data bus, the high-voltage rail, and the jumpers. The profiles
 * come from the schematics (shields.h).
 *
 * The translation of the rail to a signal: the shield has two ways to make a
 * high voltage, VPP (Q0 on: the drop resistor sets a lower rail) and VPE (Q0
 * off: the rail at the level of the pot). A firmware can use VPE as VPP, to
 * reach a voltage that the drop resistor cannot give. For the part that is no
 * difference: it gets the high voltage that it needs. So a pin that the rail
 * reaches while the regulator is on is at HIGH_VOLTAGE, on both ways. Only
 * put_rail() knows this.
 *
 * Before that translation the board checks the route of the VPP pin
 * (check_route()): the drop resistor cannot give more than kDropRouteMaxMv,
 * so a command that needs more must put VPE on the VPP pin, with Q0 off.
 */

#pragma once

#include "../socket/board.h"
#include "shields.h"

namespace ds {

class RurpBoard : public Board {
public:
    explicit RurpBoard(const ShieldMap& map);

    const char* id() const override { return map_.id; }
    const char* name() const override { return map_.name; }
    const ShieldMap& map() const { return map_; }

    std::string connect(const PartInfo& part) override;
    SocketLevels levels() const override;
    std::string limit(const std::string& rule) const override;
    std::vector<Violation> take_violations() override;

    /* The highest VPP that the drop resistor gives, with the pot at its
     * maximum (see check_route()). */
    static const uint16_t kDropRouteMaxMv = 17500;

    /* ---- The controller side: the signals of the microcontroller -------- */

    /* The latch-enable inputs of the 74HC573. */
    enum Latch : uint8_t { LATCH_LSB = 0x01, LATCH_MSB = 0x02, LATCH_CONTROL = 0x04 };

    void drive_data(uint8_t byte); /* D0..D7: output, this byte */
    void drive_data_last();        /* D0..D7: output, the last byte */
    void release_data();           /* D0..D7: input */
    void latch_enable(uint8_t latch, bool high);
    void set_ce(bool high);
    void set_oe(bool high);

    /* A command with this VPP starts (0: none). */
    void start_command(uint16_t vpp_mv) {
        vpp_mv_ = vpp_mv;
        route_reported_ = false;
    }

    /* The voltage measurement: always the value that the command asks for. */
    uint16_t measure_rail_mv() const;

private:
    bool regulator_on() const { return (control_ & kQ7RegOn) != 0; }
    void put_rail(SocketLevels* s, uint8_t pin) const;
    void follow_bus();
    void check_route();

    const ShieldMap& map_;
    uint16_t vpp_mv_ = 0;
    /* The socket pins that each value of a latch makes high. */
    uint64_t lsb_pins_[256];
    uint64_t msb_pins_[256];
    uint64_t control_pins_[256];
    uint8_t package_ = 32;
    uint8_t vpp_pin_ = 0;   /* the socket pin of the VPP pin of the part */
    uint8_t vpp_route_ = 0; /* the control bit that puts the rail on it */
    uint8_t data_ = 0;
    bool data_driven_ = false;
    uint8_t lsb_ = 0;
    uint8_t msb_ = 0;
    uint8_t control_ = 0; /* the PHYSICAL byte of the control latch */
    uint8_t enabled_ = 0; /* the latches that follow the data bus */
    bool ce_high_ = true;
    bool oe_high_ = true;
    bool route_reported_ = false; /* vpp_route once per command */
    std::vector<Violation> violations_;
};

}  // namespace ds
