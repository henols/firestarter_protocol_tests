/* The virtual socket (see socket.h). */

#include "socket.h"

#include <stdio.h>

namespace ds {
namespace {

Chip* g_chip = nullptr;
Board* g_board = nullptr;
uint64_t g_now_us = 0;

/* The socket pins of the part, from its pinout (0: the part has none). */
struct Wiring {
    Pinout pinout;
    std::vector<uint8_t> address;
    uint8_t ce = 0, oe = 0, we = 0, vcc = 0, vpp = 0;
    uint8_t first_pin = 0;        /* the socket pin before DIP pin 1 */
    uint64_t dip_mask = 0;        /* bits 1 to the number of pins */
    uint64_t high_voltage_ok = 0; /* the pins on which the datasheet allows a high voltage */
} g_wiring;

/* The /CE pulse in progress (for Chip::strobe with we_low false). */
bool g_ce_was_low = false;
uint64_t g_ce_fall_us = 0;
uint32_t g_ce_address = 0;
bool g_ce_oe_low_at_fall = false;
bool g_ce_had_write = false;

/* The write cycle in progress: /CE and /WE low, /OE high. */
bool g_write_active = false;
uint64_t g_write_start_us = 0;
uint32_t g_write_address = 0;

bool g_vpp_on = false;
bool g_vcc_on = true;
Pins g_last_pins;
bool g_have_last_pins = false;

/* ---- The log of the last bus events -------------------------------------- */

enum EventKind : uint8_t { EV_READ, EV_FLOAT, EV_WRITE, EV_PULSE, EV_VPP_ON, EV_VPP_OFF, EV_VCC_ON, EV_VCC_OFF };

struct Event {
    EventKind kind;
    uint8_t data;
    uint32_t address;
    uint64_t t_us;
    uint64_t width_us;
    uint32_t repeats;
};

const size_t kEventCount = 12;
Event g_events[kEventCount];
size_t g_event_total = 0;

void clear_cycles() {
    g_event_total = 0;
}

/* Equal events that follow each other (a polling loop) are one entry with a
 * count. */
void log_cycle(EventKind kind, uint32_t address, uint8_t data, uint64_t width_us = 0) {
    if (g_event_total) {
        Event& last = g_events[(g_event_total - 1) % kEventCount];
        if (last.kind == kind && last.address == address && last.data == data && last.width_us == width_us) {
            last.repeats++;
            return;
        }
    }
    g_events[g_event_total++ % kEventCount] = Event{kind, data, address, g_now_us, width_us, 1};
}

}  // namespace

std::vector<std::string> recent_cycles() {
    std::vector<std::string> out;
    const size_t n = g_event_total < kEventCount ? g_event_total : kEventCount;
    for (size_t i = g_event_total - n; i < g_event_total; i++) {
        const Event& e = g_events[i % kEventCount];
        char b[128];
        const unsigned long long t = (unsigned long long)e.t_us;
        const unsigned long a = (unsigned long)e.address;
        switch (e.kind) {
            case EV_READ: snprintf(b, sizeof b, "t=%lluus read %05lXh -> %02Xh", t, a, e.data); break;
            case EV_FLOAT: snprintf(b, sizeof b, "t=%lluus read %05lXh -> floating bus", t, a); break;
            case EV_WRITE:
                snprintf(b, sizeof b, "t=%lluus write %05lXh <- %02Xh (%llu us)", t, a, e.data,
                         (unsigned long long)e.width_us);
                break;
            case EV_PULSE:
                snprintf(b, sizeof b, "t=%lluus /CE pulse %05lXh, D=%02Xh (%llu us)", t, a, e.data,
                         (unsigned long long)e.width_us);
                break;
            case EV_VPP_ON: snprintf(b, sizeof b, "t=%lluus high voltage on the VPP pin", t); break;
            case EV_VPP_OFF: snprintf(b, sizeof b, "t=%lluus high voltage off the VPP pin", t); break;
            case EV_VCC_ON: snprintf(b, sizeof b, "t=%lluus VCC on", t); break;
            default: snprintf(b, sizeof b, "t=%lluus VCC off", t); break;
        }
        std::string line = b;
        if (e.repeats > 1) {
            line += " x" + std::to_string(e.repeats);
        }
        out.push_back(line);
    }
    return out;
}

namespace {

/* The socket pin of the DIP pin with the token (0: none). */
uint8_t pin_of(const Pinout& p, const char* token) {
    const uint8_t n = pin_with(p, token);
    return n ? socket_pin(n, p.pins) : 0;
}

Wiring wire(const Chip& chip, const Pinout& p) {
    Wiring w;
    w.pinout = p;
    w.first_pin = (uint8_t)(socket_pin(1, p.pins) - 1);
    w.dip_mask = (((uint64_t)1 << p.pins) - 1) << 1;
    for (uint8_t n = 1; n <= p.pins; n++) {
        const int a = address_bit(p.pin[n - 1]);
        if (a >= 0) {
            if (w.address.size() <= (size_t)a) {
                w.address.resize((size_t)a + 1, 0);
            }
            w.address[(size_t)a] = socket_pin(n, p.pins);
        }
    }
    w.ce = pin_of(p, "CE");
    w.oe = pin_of(p, "OE");
    w.vcc = pin_of(p, "VCC");
    w.we = pin_of(p, "WE");
    if (!w.we && pin_of(p, "PGM") != w.ce) {
        w.we = pin_of(p, "PGM");
    }
    if (!w.ce || !w.oe || !w.vcc || w.address.size() < 10) {
        throw Unsupported{std::string("the pinout has no /CE, /OE, VCC or address pins: ") + (p.cite ? p.cite : "?")};
    }
    const uint8_t vpp = chip.vpp_pin(p.pins);
    w.vpp = vpp ? socket_pin(vpp, p.pins) : 0;
    const uint8_t hv = chip.high_voltage_pins();
    w.high_voltage_ok = (w.vpp ? (uint64_t)1 << w.vpp : 0) | ((hv & HV_A9) ? (uint64_t)1 << w.address[9] : 0) |
                        ((hv & HV_OE) ? (uint64_t)1 << w.oe : 0);
    return w;
}

/* The logic level of a pin. A supply that feeds the pin holds it high. A high
 * voltage does not change the logic signal of the pin: the models read that
 * voltage from Pins::a9, oe and vpp. */
bool high(const SocketLevels& s, uint8_t pin) {
    return (((s.high | s.fed) >> pin) & 1u) != 0;
}

Pins pins_from(const SocketLevels& s) {
    const Wiring& w = g_wiring;
    Pins p;
    p.address = 0;
    for (size_t a = 0; a < w.address.size(); a++) {
        if (w.address[a] && high(s, w.address[a])) {
            p.address |= (uint32_t)1 << a;
        }
    }
    p.dip = ((s.high | s.fed) >> w.first_pin) & w.dip_mask;
    p.data = s.data;
    p.data_driven = s.data_driven;
    p.ce_low = !high(s, w.ce);
    p.oe_low = !high(s, w.oe);
    p.we_low = w.we && !high(s, w.we);
    p.vcc = s.level(w.vcc);
    p.vpp = w.vpp ? s.level(w.vpp) : LOGIC_LOW;
    p.a9 = s.level(w.address[9]);
    p.oe = s.level(w.oe);
    return p;
}

/* The name of a socket pin of the part. */
std::string pin_name(uint8_t socket) {
    const int n = socket - (32 - g_wiring.pinout.pins) / 2;
    if (n < 1 || n > g_wiring.pinout.pins) {
        return "socket pin " + std::to_string(socket);
    }
    return "pin " + std::to_string(n) + " (" + g_wiring.pinout.pin[(size_t)n - 1] + ")";
}

}  // namespace

void board_changed() {
    if (!g_chip || !g_board) {
        return;
    }
    const SocketLevels s = g_board->levels();
    const Pins p = pins_from(s);

    /* A high voltage on a pin whose datasheet does not allow it. */
    uint8_t hv_pin = 0;
    for (uint8_t n = 1; s.high_voltage && n <= 32; n++) {
        if (!is_hv(s.level(n))) {
            continue;
        }
        hv_pin = n;
        if (!((g_wiring.high_voltage_ok >> n) & 1u)) {
            g_chip->rule(g_now_us, "stray_hv", "%s on %s; the datasheet allows no high voltage there",
                         level_name(HIGH_VOLTAGE), pin_name(n).c_str());
        }
    }

    const bool vpp = is_hv(p.vpp);
    if (vpp != g_vpp_on) {
        g_vpp_on = vpp;
        log_cycle(vpp ? EV_VPP_ON : EV_VPP_OFF, 0, 0);
        g_chip->vpp(vpp, g_now_us);
    }
    if ((p.vcc == LOGIC_HIGH) != g_vcc_on) {
        g_vcc_on = p.vcc == LOGIC_HIGH;
        log_cycle(g_vcc_on ? EV_VCC_ON : EV_VCC_OFF, 0, 0);
        g_chip->vcc_switched(g_vcc_on, g_now_us);
    }
    /* Every row of the mode table of a part has VCC at its operating level,
     * and the EPROM datasheets apply VCC before VPP. */
    if (!g_vcc_on && (p.ce_low || hv_pin)) {
        g_chip->rule(g_now_us, "vcc_off",
                     "%s with VCC off; every mode of the part has VCC at its operating level [the mode table of the "
                     "part]",
                     p.ce_low ? "/CE low" : ("a high voltage on " + pin_name(hv_pin)).c_str());
    }
    if (g_vcc_on && p.data_driven && g_chip->outputs_enabled(p)) {
        g_chip->rule(g_now_us, "bus_contention",
                     "the programmer drives D0-D7 (%02Xh) while /CE and /OE are low and the part drives them too; in "
                     "the read mode only the part may drive them [the read mode of the mode table of the part]",
                     (unsigned)p.data);
    }

    if (p.ce_low && !g_ce_was_low) {
        g_ce_had_write = false;
        g_ce_fall_us = g_now_us;
        g_ce_address = p.address;
        g_ce_oe_low_at_fall = p.oe_low;
    }
    if (!g_have_last_pins || p != g_last_pins) {
        g_last_pins = p;
        g_have_last_pins = true;
        g_chip->pins(p, g_now_us);
    }

    /* The write cycle: the later fall of /CE or /WE latches the address, the
     * first rise latches the data. /OE low stops the cycle with no write. */
    const bool writing = p.ce_low && p.we_low && !p.oe_low;
    if (writing && !g_write_active) {
        g_write_active = true;
        g_write_start_us = g_now_us;
        g_write_address = p.address;
        g_ce_had_write = true;
    } else if (!writing && g_write_active) {
        g_write_active = false;
        if (!p.oe_low && g_vcc_on) {
            log_cycle(EV_WRITE, g_write_address, p.data, g_now_us - g_write_start_us);
            g_chip->strobe(g_write_address, p.data, true, g_write_start_us, g_now_us);
        }
    }
    /* A /CE pulse with no write cycle in it: /WE was high all the time. */
    if (!p.ce_low && g_ce_was_low && !g_ce_had_write && !g_ce_oe_low_at_fall && !p.oe_low && g_vcc_on) {
        log_cycle(EV_PULSE, g_ce_address, p.data, g_now_us - g_ce_fall_us);
        g_chip->strobe(g_ce_address, p.data, false, g_ce_fall_us, g_now_us);
    }
    g_ce_was_low = p.ce_low;
}

void attach(Chip& chip, const Pinout& pinout, Board& board) {
    g_wiring = wire(chip, pinout);
    g_chip = nullptr;
    const std::string reason = board.connect(PartInfo{&g_wiring.pinout, g_wiring.vpp});
    if (!reason.empty()) {
        throw Unsupported{reason};
    }
    g_chip = &chip;
    g_board = &board;
    g_now_us = 0;
    g_ce_was_low = false;
    g_ce_had_write = false;
    g_write_active = false;
    g_vpp_on = false;
    g_have_last_pins = false;
    g_vcc_on = pins_now().vcc == LOGIC_HIGH;
    chip.vcc_on = g_vcc_on;
    chip.power_up_in_test = false;
    chip.powered_at_us = 0;
    clear_cycles();
    cycle_source() = recent_cycles;
    board_changed();
}

void detach() {
    g_chip = nullptr;
    g_board = nullptr;
    cycle_source() = nullptr;
}

Chip* attached() { return g_chip; }
uint64_t now_us() { return g_now_us; }
void elapse_us(uint64_t us) { g_now_us += us; }
Pins pins_now() { return pins_from(g_board->levels()); }

uint8_t sample_data() {
    g_now_us += 1;
    const SocketLevels s = g_board->levels();
    /* The controller reads its own output byte while it drives the bus. */
    if (s.data_driven) {
        return s.data;
    }
    const Pins p = pins_from(s);
    if (p.vcc == LOGIC_HIGH && g_chip->outputs_enabled(p)) {
        const uint8_t value = g_chip->read(p.address, g_now_us);
        log_cycle(EV_READ, p.address, value);
        return value;
    }
    g_chip->floating_read(p, g_now_us);
    log_cycle(EV_FLOAT, p.address, 0xFF);
    return 0xFF; /* a floating bus reads high through the pull-ups */
}

}  // namespace ds
