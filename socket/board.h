/*
 * The interface between the socket and the hardware that drives it. A board
 * gives the level of each socket pin. It knows no chip type: it gets only what
 * a person needs to set its jumpers (the package and the VPP pin).
 *
 * To test other hardware, write another class with this interface.
 */

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "chip.h"
#include "pinout.h"

namespace ds {

/* The levels on the 32-pin socket. A part with fewer pins sits at the bottom
 * (socket_pin()). */
struct SocketLevels {
    /* One bit for each socket pin: bit n is pin n. */
    uint64_t high = 0;         /* the logic signal of the pin is high */
    uint64_t fed = 0;          /* a supply holds the pin at LOGIC_HIGH, for each logic signal */
    uint64_t high_voltage = 0; /* the pin has its high voltage */
    uint8_t data = 0;          /* the byte on D0..D7 while the board drives them */
    bool data_driven = false;  /* the board drives D0..D7 */

    static uint64_t pin_bit(int pin) { return (uint64_t)1 << pin; }

    void set(int pin, bool on) { high = on ? high | pin_bit(pin) : high & ~pin_bit(pin); }

    Level level(int pin) const {
        return (high_voltage & pin_bit(pin)) ? HIGH_VOLTAGE : ((high | fed) & pin_bit(pin)) ? LOGIC_HIGH : LOGIC_LOW;
    }
};

/* The part, as the board sees it. */
struct PartInfo {
    const Pinout* pinout = nullptr;
    uint8_t vpp_socket_pin = 0; /* 0: the part has no VPP pin */
};

class Board {
public:
    virtual ~Board() {}

    virtual const char* id() const = 0;   /* for the command line and the report */
    virtual const char* name() const = 0;

    /* Sets the jumpers for the part and all signals to their state after a
     * reset. Returns "" or the reason why the board cannot serve the part. */
    virtual std::string connect(const PartInfo& part) = 0;

    /* The levels now. The board calls board_changed() (socket.h) after each
     * change. */
    virtual SocketLevels levels() const = 0;

    /* For a broken rule of the part (its key): the reason why this board
     * cannot give the levels that the rule asks for, with any firmware. ""
     * when a firmware can meet the rule. */
    virtual std::string limit(const std::string& rule) const {
        (void)rule;
        return "";
    }

    /* The rules of the board that the programmer broke since the last call.
     * A board rule is a choice of the programmer, so it is never a limit. */
    virtual std::vector<Violation> take_violations() { return {}; }
};

}  // namespace ds
