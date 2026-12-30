/*
 * A second programmer, with its own board: a bench that drives each socket pin
 * directly. It shares no code with the RURP shield and no code with a
 * firmware. It reads every part, and writes a static RAM.
 *
 * It shows that the chips and the protocol tests do not depend on one
 * hardware or on one firmware, and it is the example for a new adapter.
 */

#include "../../harness/programmer.h"
#include "../../socket/socket.h"

namespace ds {
namespace {

class BenchBoard : public Board {
public:
    const char* id() const override { return "bench"; }
    const char* name() const override { return "Bench"; }

    std::string connect(const PartInfo& part) override {
        pinout_ = *part.pinout;
        now_ = SocketLevels();
        for (uint8_t n = 1; n <= pinout_.pins; n++) {
            const std::string& pin = pinout_.pin[n - 1];
            /* Idle: supplies on, the active-low inputs high, the address 0. */
            now_.set(socket_pin(n, pinout_.pins), pin != "GND" && address_bit(pin) < 0);
        }
        return "";
    }

    SocketLevels levels() const override { return now_; }

    uint32_t size() const {
        uint32_t bytes = 1;
        for (const std::string& pin : pinout_.pin) {
            bytes <<= address_bit(pin) >= 0 ? 1 : 0;
        }
        return bytes;
    }

    void address(uint32_t a) {
        for (uint8_t n = 1; n <= pinout_.pins; n++) {
            const int bit = address_bit(pinout_.pin[n - 1]);
            if (bit >= 0) {
                now_.set(socket_pin(n, pinout_.pins), ((a >> bit) & 1u) != 0);
            }
        }
        board_changed();
    }

    void pin(const char* token, bool high) {
        now_.set(socket_pin(pin_with(pinout_, token), pinout_.pins), high);
        board_changed();
    }

    void drive(uint8_t byte) {
        now_.data = byte;
        now_.data_driven = true;
        board_changed();
    }

    void release() {
        now_.data_driven = false;
        board_changed();
    }

private:
    Pinout pinout_;
    SocketLevels now_;
};

BenchBoard g_board;

bool is_ram(const std::string& chip) {
    for (const char* ram : {"HM6116", "HM62256B", "HM628128D", "FM1608", "DS1245AB"}) {
        if (chip == ram) {
            return true;
        }
    }
    return false;
}

class Bench : public Programmer {
public:
    std::vector<Board*> boards() override { return {&g_board}; }

    bool supports(const std::string&, ChipSupport* support) override {
        support->handler = "adapters/bench/bench.cpp";
        return true;
    }

    void reset(Board&) override {}

    Outcome run(const Request& request, const std::vector<uint8_t>& data) override {
        Outcome out;
        if (request.op == OP_READ) {
            for (uint32_t a = 0; a < g_board.size(); a++) {
                g_board.address(a);
                g_board.pin("CE", false);
                g_board.pin("OE", false);
                elapse_us(1);
                out.data.push_back(sample_data());
                g_board.pin("OE", true);
                g_board.pin("CE", true);
            }
        } else if (request.op == OP_WRITE && is_ram(request.chip)) {
            for (uint32_t i = 0; i < data.size(); i++) {
                g_board.address(request.start + i);
                g_board.drive(data[i]);
                g_board.pin("CE", false);
                g_board.pin("WE", false);
                elapse_us(1);
                g_board.pin("WE", true);
                g_board.pin("CE", true);
                g_board.release();
            }
        } else {
            throw Unsupported{"the bench does not have this operation"};
        }
        attached()->finish(now_us());
        return out;
    }
};

}  // namespace

Programmer& programmer() {
    static Bench bench;
    return bench;
}

}  // namespace ds
