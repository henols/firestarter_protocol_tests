/*
 * The interface between the socket and the part in it: the pin levels that
 * the socket gives, and the base class of every datasheet model. The models
 * (chips/) know this file and pinout.h. They do not know which board or firmware
 * drives the pins.
 */

#pragma once

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

#include <set>
#include <string>
#include <vector>

namespace ds {

/* One break of a datasheet rule: the time, a short key that names the rule,
 * and the text with the citation. */
struct Violation {
    uint64_t t_us;
    std::string key;
    std::string rule;
    std::vector<std::string> cycles; /* the last bus events before the break */
    bool ignored_pulse = false;      /* the part ignored a pulse because of this break */
};

/* The bus events that a violation gets. The socket sets it. */
inline std::vector<std::string> (*&cycle_source())() {
    static std::vector<std::string> (*source)() = nullptr;
    return source;
}

/* The state of a pin. The tests check signals, not voltages: every voltage
 * always has the datasheet value for the pin and the mode (docs/METHOD.md,
 * "Voltages"). So one state is enough for the high voltages (VPP, VPPH, VPE,
 * VID, VH, VHH): the pin has it, or not. How a board makes it is the matter
 * of the board. */
enum Level : uint8_t {
    LOGIC_LOW,    /* VIL, VSS, 0 V */
    LOGIC_HIGH,   /* VIH, VCC */
    HIGH_VOLTAGE, /* the high voltage that the datasheet gives for this pin */
};

inline bool is_hv(Level l) {
    return l == HIGH_VOLTAGE;
}

inline const char* level_name(Level l) {
    return l == LOGIC_LOW ? "LOGIC_LOW" : l == LOGIC_HIGH ? "LOGIC_HIGH" : "HIGH_VOLTAGE";
}

/* The pin levels of the part, as the socket sees them. A model gets the full
 * set each time one of them changes (Chip::pins). */
struct Pins {
    uint32_t address;  /* A0..An, logic levels from the bus lines */
    uint64_t dip;      /* bit n: DIP pin n is logic high, for a pin with no field here (CS2, RESET#) */
    uint8_t data;      /* the byte that the programmer drives on D0..D7 */
    bool data_driven;  /* the programmer drives D0..D7 */
    bool ce_low;       /* /CE */
    bool oe_low;       /* the /OE logic signal */
    bool we_low;       /* /WE or /PGM (BusMap::rw_line); false if none */
    Level vcc;         /* LOGIC_HIGH: VCC on; LOGIC_LOW: VCC off */
    Level vpp;         /* the part's VPP pin; for VPP on /OE, the OE/VPP pin */
    Level a9;          /* the part's A9 pin */
    Level oe;          /* the part's /OE pin: a high voltage, or the /OE logic level */

    bool pin_high(int n) const { return ((dip >> n) & 1u) != 0; }
};

inline bool operator==(const Pins& a, const Pins& b) {
    return a.address == b.address && a.dip == b.dip && a.data == b.data && a.data_driven == b.data_driven && a.ce_low == b.ce_low &&
           a.oe_low == b.oe_low && a.we_low == b.we_low && a.vcc == b.vcc && a.vpp == b.vpp && a.a9 == b.a9 &&
           a.oe == b.oe;
}
inline bool operator!=(const Pins& a, const Pins& b) {
    return !(a == b);
}

/* A behavioral model of one part, written from its datasheet. */
class Chip {
public:
    virtual ~Chip() {}

    /* All pin levels, each time one of them changes. A model that implements
     * this hook gets every edge and every voltage change in order. */
    virtual void pins(const Pins& p, uint64_t t_us) {
        (void)p;
        (void)t_us;
    }

    /* A bus cycle with /OE high ended.
     *   we_low true: a write cycle (/CE and /WE low at the same time) ended.
     *     The address is the one at the later falling edge of /CE or /WE, the
     *     data the one at the first rising edge. start_us and end_us are the
     *     times of those two edges.
     *   we_low false: a /CE pulse with /WE high all the time (no write). The
     *     address is the one at the falling edge of /CE, the data the one at
     *     the rising edge. */
    virtual void strobe(uint32_t address, uint8_t data, bool we_low, uint64_t start_us, uint64_t end_us) {
        (void)address;
        (void)data;
        (void)we_low;
        (void)start_us;
        (void)end_us;
    }

    /* A read of D0..D7 while outputs_enabled() is true. */
    virtual uint8_t read(uint32_t address, uint64_t t_us) = 0;

    /* A read of D0..D7 while outputs_enabled() is false: the bus floats and
     * the programmer reads FFh. A model records here a rule for a read at the
     * wrong levels (for example a verify with G/VPP still at VPP). */
    virtual void floating_read(const Pins& p, uint64_t t_us) {
        (void)p;
        (void)t_us;
    }

    /* The high voltage on the VPP pin of the part went on or off. */
    virtual void vpp(bool on, uint64_t t_us) {
        (void)on;
        (void)t_us;
    }

    /* The command ended: the harness calls this after the handler returned.
     * A model checks here the rules of the end of an algorithm. */
    virtual void finish(uint64_t t_us) { (void)t_us; }

    /* The part drives D0..D7 at these pin levels (the read rows of its mode
     * or truth table). The default: /CE and /OE low, /WE high. The socket
     * records "bus_contention" when the programmer drives D0..D7 at the same
     * time. */
    virtual bool outputs_enabled(const Pins& p) const { return p.ce_low && p.oe_low && !p.we_low; }

    /* The pins other than the VPP pin on which the datasheet allows a high
     * voltage (HV_A9, HV_OE). The socket records a "stray_hv" violation for
     * a high voltage on any other pin. */
    virtual uint8_t high_voltage_pins() const { return 0; }

    /* The memory array of the part, or nullptr. The harness keeps a copy at the
     * start of a write, so a test can check that the write changed no byte
     * outside its range. */
    virtual const std::vector<uint8_t>* memory() const { return nullptr; }

    /* The memory array, for a test that fills it before a command. nullptr
     * when the part has no memory() array. */
    std::vector<uint8_t>* mutable_memory() { return const_cast<std::vector<uint8_t>*>(memory()); }

    /* The datasheet pin number of the VPP pin of the part in the package
     * with `pins` pins. 0: the part has no VPP pin. A part with VPP on /OE
     * gives the /OE pin. */
    virtual uint8_t vpp_pin(uint8_t pins) const {
        (void)pins;
        return 0;
    }

    /* VCC of the part switched (a board can switch it). The socket calls this
     * before pins(). A part with VCC on at attach() was powered before the
     * test, so it has no power-up time in the test. */
    void vcc_switched(bool on, uint64_t t_us) {
        vcc_on = on;
        if (on) {
            powered_at_us = t_us;
            power_up_in_test = true;
        }
    }

    /* The time since VCC rose: 0 with VCC off, UINT64_MAX when VCC was on
     * from attach(). */
    uint64_t powered_for(uint64_t t_us) const {
        if (!vcc_on) {
            return 0;
        }
        return power_up_in_test ? t_us - powered_at_us : UINT64_MAX;
    }

    /* A power-up time of the datasheet (for example tPUR, tPUW): records the
     * rule `key` when an access comes less than need_us after VCC
     * rose. Returns true then. need_us 0: the part has no such time. */
    bool before_power_up(uint64_t t_us, uint64_t need_us, const char* key, const char* access, const char* part,
                         const char* cite) {
        if (need_us == 0 || powered_for(t_us) >= need_us) {
            return false;
        }
        rule(t_us, key, "%s: %s %llu us after VCC rose; %s is %llu us [%s]", part, access,
             (unsigned long long)powered_for(t_us), key, (unsigned long long)need_us, cite);
        return true;
    }

    bool vcc_on = true;
    bool power_up_in_test = false;
    uint64_t powered_at_us = 0;

    /* Records a violation with a key, once for each key: a
     * rule that breaks again adds nothing new. */
    void rule(uint64_t t_us, const char* key, const char* fmt, ...) {
        if (!reported.insert(key).second) {
            return;
        }
        char buf[360];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(buf, sizeof(buf), fmt, ap);
        va_end(ap);
        record(t_us, key, buf);
    }

    /* Records a violation with a key. */
    void record(uint64_t t_us, const char* key, const char* text) {
        violations.push_back(Violation{
            t_us, key, text, cycle_source() ? cycle_source()() : std::vector<std::string>()});
    }

    /* The part ignored a pulse because of the break of the rule with this
     * key: the pulse changed no cell. */
    void ignored_pulse(const char* key) {
        for (Violation& v : violations) {
            if (v.key == key) {
                v.ignored_pulse = true;
                return;
            }
        }
    }

    /* True when a violation with this key was recorded. */
    bool has(const char* key) const {
        for (const Violation& v : violations) {
            if (v.key == key) {
                return true;
            }
        }
        return false;
    }

    /* The text of the first violation with this key, or "". */
    std::string text_of(const char* key) const {
        for (const Violation& v : violations) {
            if (v.key == key) {
                return v.rule;
            }
        }
        return "";
    }

    /* The violations, for an assertion message. Each violation has its last
     * bus events. */
    std::string violations_text() const {
        std::string s;
        for (const Violation& v : violations) {
            s += (s.empty() ? "" : "; ") + v.key + ": " + v.rule;
            for (const std::string& cycle : v.cycles) {
                s += "\n    " + cycle;
            }
        }
        return s;
    }

    /* Every key, for a message: "rules broken: k1 k2 ...". */
    std::string keys_text() const {
        std::string out = "rules broken:";
        for (const Violation& v : violations) {
            out += " ";
            out += v.key.empty() ? "?" : v.key;
        }
        return out;
    }

    std::vector<Violation> violations;
    size_t violations_taken = 0; /* the number that the harness has reported */

private:
    std::set<std::string> reported;
};

/* Chip::high_voltage_pins(). */
static const uint8_t HV_A9 = 0x01; /* A9 at VID (identifier, margin mode, erase) */
static const uint8_t HV_OE = 0x02; /* /OE at VHH, on a part whose VPP is not on /OE */

/* The socket pin of a pin of the part: the part sits at the bottom of the
 * 32-pin socket, so pin n is socket pin n + (32 - pins) / 2 on both sides. */
inline uint8_t socket_pin(uint8_t chip_pin, uint8_t pins) {
    return (uint8_t)(chip_pin + (32 - pins) / 2);
}

}  // namespace ds
