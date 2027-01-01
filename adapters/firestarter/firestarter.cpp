/*
 * The adapter to henols/firestarter_fw on the RURP shield. It supplies the
 * board functions under the handlers from the virtual shield, and runs a
 * command the way firestarter.cpp loop() does. The shield register code of the
 * firmware (rurp_register_utils.h) is under test, so it is the real one.
 */

#include <Arduino.h>
#include <ArduinoFake.h>

#include <algorithm>

#include "eprom_operations.h"
#include "eprom_rows.h"
#include "firestarter.h"
#include "memory.h"
#include "messages.h"
#include "operation_utils.h"
#include "rurp_shield.h"

/* The host sends the boot block lockout of a 0x05 row on bit 0x800, the bit
 * of FLAG_UNLOCK_555. A firmware without the name ignores the bit on 0x05. */
#ifndef FLAG_BOOT_BLOCK_LOCKOUT
#define FLAG_BOOT_BLOCK_LOCKOUT FLAG_UNLOCK_555
#endif
#include "rurp_vpp.h"
extern "C" {
#include "rurp_voltage_math.h"
}

#include "../../harness/programmer.h"
#include "../../shields/rurp_board.h"
#include "../../socket/socket.h"
#include "perf.h"
#include "rows.h"

/* The shadow registers of the firmware (fw_registers.cpp). */
extern uint8_t lsb_address;
extern uint8_t msb_address;
extern rurp_register_t control_register;
extern uint32_t regulator_off_ms;

/* The wire value of the flag. A firmware whose CF_FLAGS_MASK does not have
   0x1000 refuses a frame with this bit (MSG_ERR_BAD_COMMAND, reason FLAGS), so
   the flag needs a firmware that defines it. This adapter calls the handlers
   directly and does not run the frame decoder, so it does not show that
   refusal. */
#ifndef FLAG_MARGIN_MODE
#define FLAG_MARGIN_MODE 0x1000
#endif

/* The algorithm field of the flags and its codes, as the host sends them
   (eprom_rows.h of the firmware). A firmware without the field refuses a
   frame with these bits (MSG_ERR_BAD_COMMAND, reason FLAGS). */
#ifndef FLAG_ALGORITHM_SHIFT
#define FLAG_ALGORITHM_SHIFT 13
#endif
#ifndef EPROM_ALGORITHM_X25_3X
#define EPROM_ALGORITHM_X25_3X 1
#endif
#ifndef EPROM_ALGORITHM_X15_4X
#define EPROM_ALGORITHM_X15_4X 2
#endif
#ifndef EPROM_ALGORITHM_X20_1X
#define EPROM_ALGORITHM_X20_1X 3
#endif

/* ---- The board under the firmware ---------------------------------------- */

namespace {

/* The algorithm code of the row options. 0: the row default. */
uint16_t algorithm_code(uint16_t options) {
    if (options & ds::firestarter::OPT_X25_3X) return EPROM_ALGORITHM_X25_3X;
    if (options & ds::firestarter::OPT_X15_4X) return EPROM_ALGORITHM_X15_4X;
    if (options & ds::firestarter::OPT_X20_1X) return EPROM_ALGORITHM_X20_1X;
    return 0;
}

/* The latch-enable and strobe pins of the board. */
uint8_t latch_of(uint8_t pin) {
    switch (pin) {
        case LEAST_SIGNIFICANT_BYTE: return ds::RurpBoard::LATCH_LSB;
        case MOST_SIGNIFICANT_BYTE: return ds::RurpBoard::LATCH_MSB;
        case CONTROL_REGISTER: return ds::RurpBoard::LATCH_CONTROL;
        default: return 0;
    }
}

/* A calibrated board: 1019 mV is a plausible bandgap, not the nominal value,
 * which makes the firmware warn. The revision comes from the shield. */
rurp_configuration_t g_config = {CONFIG_VERSION, VALUE_R1, VALUE_R2, 0, 1019};

/* Serial.write() of the firmware. */
std::vector<uint8_t> g_serial;
size_t g_ack = 0;

/* The revision that the firmware reads. The revisions of one shield profile
 * have the same nets and the firmware treats them alike, except Rev 0: it has
 * no VPP measurement, so the firmware refuses some commands on it. */
uint8_t revision_of(ds::Shield shield) {
    switch (shield) {
        case ds::SHIELD_REV_0_1: return REVISION_1;
        case ds::SHIELD_REV_2_0: return REVISION_2_0;
        default: return REVISION_2_2;
    }
}

/* The shield of the test that runs. */
ds::RurpBoard* g_shield = nullptr;

/* The state that the firmware has after a power-on, on this shield. */
void power_on() {
    g_config.hardware_revision = revision_of(g_shield->map().shield);
    lsb_address = 0;
    msb_address = 0;
    control_register = 0;
    regulator_off_ms = 0;
}

}  // namespace

extern "C" {

void rurp_write_data_buffer(uint8_t data) {
    PERF_CHARGE(P_DATA_WRITE);
    g_shield->drive_data(data);
}

void rurp_set_data_output() {
    PERF_CHARGE(P_DATA_OUTPUT);
    g_shield->drive_data_last();
}

void rurp_set_data_input() {
    PERF_CHARGE(P_DATA_INPUT);
    g_shield->release_data();
}

/* The socket adds 1 us to the clock for each read. */
uint8_t rurp_read_data_buffer() {
    PERF_CHARGE(P_DATA_READ);
    PERF_WAIT(1);
    return ds::sample_data();
}

uint16_t rurp_read_voltage_mv() {
    PERF_CHARGE(P_VOLTAGE);
    return g_shield->measure_rail_mv();
}

void rurp_set_control_pin(uint8_t pin, uint8_t state) {
    if (const uint8_t latch = latch_of(pin)) {
        PERF_CHARGE(P_LATCH_ENABLE);
        g_shield->latch_enable(latch, state != 0);
    } else if (pin == OUTPUT_ENABLE) {
        PERF_CHARGE(P_OE);
        g_shield->set_oe(state != 0);
    } else if (pin == CHIP_ENABLE) {
        PERF_CHARGE(P_CE);
        g_shield->set_ce(state != 0);
    }
}

#if defined(RURP_HAS_LATCH_WRITE)
/* A board that writes a latch in its own code: the byte on D0..D7, then one
 * pulse of the latch enable, with no delay. */
void rurp_latch_write(uint8_t reg, uint8_t data) {
    const uint8_t latch = latch_of(reg);
    if (!latch) {
        return;
    }
    PERF_CHARGE(P_LATCH_WRITE);
    g_shield->drive_data(data);
    g_shield->latch_enable(latch, true);
    g_shield->latch_enable(latch, false);
}
#endif

uint16_t rurp_read_vcc_mv() { return 5000; }
long rurp_get_bandgap_adc_reading() { return 0; }
uint8_t rurp_user_button_pressed() { return 0; }
void rurp_watchdog_start() {}
void rurp_watchdog_reset() { PERF_CHARGE(P_WATCHDOG); }
void rurp_board_setup() {}
void rurp_load_config() {}
void rurp_save_config(rurp_configuration_t*) {}
void rurp_validate_config(rurp_configuration_t*) {}
rurp_configuration_t* rurp_get_config() { return &g_config; }
bool rurp_serial_port_host_gone() {
    PERF_CHARGE(P_HOST_GONE);
    return false;
}
void op_reset_timeout() {}

/* The operator set the voltage with the potentiometer. */
rurp_vpp_control_mode_t rurp_vpp_control_mode(void) { return RURP_VPP_CONTROL_MANUAL; }
rurp_vpp_result_t rurp_set_vpp_target_mv(uint16_t, uint16_t, uint16_t) { return RURP_VPP_MANUAL_ADJUSTMENT_REQUIRED; }
void rurp_disable_vpp_control(void) {}

}  // extern "C"

#ifdef SERIAL_ON_IO
/* A board whose serial port shares the data bus switches the UART off the
 * bus for a command, and back on to send. */
void rurp_set_programmer_mode() { PERF_CHARGE(P_PROGRAMMER_MODE); }
void rurp_set_communication_mode() { PERF_CHARGE(P_COMMUNICATION_MODE); }
#endif

/* ArduinoFake declares this operator and does not define it. */
Serial_::operator bool() { return true; }

namespace {

/* delay(), delayMicroseconds(), millis() and micros() use the socket clock.
 * A fakeit stub would record each call, and the polling loops of an erase
 * make millions of calls. */
struct SocketClock : FunctionFake {
    static FunctionFake& m() { return getArduinoFakeContext()->Mocks->Function.get(); }

    unsigned long millis(void) override {
        PERF_CHARGE(P_MILLIS);
        return (unsigned long)(ds::now_us() / 1000ULL);
    }
    unsigned long micros(void) override {
        PERF_CHARGE(P_MICROS);
        return (unsigned long)ds::now_us();
    }
    void delay(unsigned long ms) override {
        PERF_CHARGE(P_DELAY_MS);
        PERF_WAIT((uint64_t)ms * 1000ULL);
        ds::elapse_us((uint64_t)ms * 1000ULL);
    }
    void delayMicroseconds(unsigned int us) override {
        PERF_CHARGE(P_DELAY_US);
        PERF_WAIT(us);
        ds::elapse_us(us);
    }

    void init(void) override { m().init(); }
    void loop(void) override { m().loop(); }
    void setup(void) override { m().setup(); }
    void pinMode(uint8_t p, uint8_t v) override { m().pinMode(p, v); }
    void digitalWrite(uint8_t p, uint8_t v) override { m().digitalWrite(p, v); }
    int digitalRead(uint8_t p) override { return m().digitalRead(p); }
    int analogRead(uint8_t p) override { return m().analogRead(p); }
    void analogReference(uint8_t v) override { m().analogReference(v); }
    void analogWrite(uint8_t p, int v) override { m().analogWrite(p, v); }
    unsigned long pulseIn(uint8_t p, uint8_t s, unsigned long t) override { return m().pulseIn(p, s, t); }
    unsigned long pulseInLong(uint8_t p, uint8_t s, unsigned long t) override { return m().pulseInLong(p, s, t); }
    void shiftOut(uint8_t d, uint8_t c, uint8_t o, uint8_t v) override { m().shiftOut(d, c, o, v); }
    uint8_t shiftIn(uint8_t d, uint8_t c, uint8_t o) override { return m().shiftIn(d, c, o); }
    void detachInterrupt(uint8_t i) override { m().detachInterrupt(i); }
    void attachInterrupt(uint8_t i, void (*f)(void), int mode) override { m().attachInterrupt(i, f, mode); }
    void cli() override { m().cli(); }
    void sei() override { m().sei(); }
    void tone(uint8_t p, unsigned int f, unsigned long d) override { m().tone(p, f, d); }
    void noTone(uint8_t p) override { m().noTone(p); }
    long random(long a) override { return m().random(a); }
    long random(long a, long b) override { return m().random(a, b); }
    void randomSeed(unsigned long s) override { m().randomSeed(s); }
    long map(long x, long a, long b, long c, long d) override { return m().map(x, a, b, c, d); }
    void yield() override { m().yield(); }
};

/* One frame of the firmware: 4 bytes magic, 2 bytes length (big-endian: the
 * id, the params and the crc), the id, the params, the crc, 1 anchor byte. */
struct Frame {
    uint8_t id;
    std::vector<uint8_t> params;
};

std::vector<Frame> frames() {
    std::vector<Frame> out;
    size_t at = 0;
    while (at + 7 <= g_serial.size()) {
        const size_t length = ((size_t)g_serial[at + 4] << 8) | g_serial[at + 5];
        const size_t size = 4 + 2 + length + 1;
        if (length < 2 || at + size > g_serial.size()) {
            break;
        }
        const auto params = g_serial.begin() + (long)at + 7;
        out.push_back(Frame{g_serial[at + 6], std::vector<uint8_t>(params, params + (long)length - 2)});
        at += size;
    }
    return out;
}

uint8_t command_of(ds::Operation op) {
    switch (op) {
        case ds::OP_READ: return CMD_READ;
        case ds::OP_WRITE: return CMD_WRITE;
        case ds::OP_ERASE: return CMD_ERASE;
        case ds::OP_CHIP_ID: return CMD_CHECK_CHIP_ID;
        case ds::OP_LOCK_STATUS: return CMD_LOCK_STATUS;
        case ds::OP_SDP_LOCK: return CMD_SDP_LOCK;
        case ds::OP_SDP_UNLOCK: return CMD_SDP_UNLOCK;
        default: return CMD_RAM_TEST;
    }
}

/* The pin map with the fields that apply_memory() in command_decoder.c
 * derives: matching_lines is the count of leading lines that map An to bus
 * line n. */
bus_config_t bus_config_of(const ds::firestarter::BusMap& map) {
    bus_config_t bus;
    memset(&bus, 0, sizeof(bus));
    static_assert(ADDRESS_LINES_SIZE == ds::firestarter::kMaxAddressLines, "BusMap has the size of bus_config_t");
    memcpy(bus.address_lines, map.address_lines, sizeof(bus.address_lines));
    bus.rw_line = map.rw_line;
    bus.vpp_line = map.vpp_line;
    bus.static_high_mask = map.static_high_mask;
    uint8_t count = 0;
    while (count < ADDRESS_LINES_SIZE && bus.address_lines[count] != 0xFF) {
        bus.address_mask |= (uint32_t)1 << bus.address_lines[count];
        if (bus.matching_lines == count && bus.address_lines[count] == count) {
            bus.matching_lines = (uint8_t)(count + 1);
        }
        count++;
    }
    if (count == 0) {
        bus.address_mask = 0xFFFF;
    }
    return bus;
}

/* One pass of the command switch of firestarter.cpp loop() for a command
 * without data frames. Returns true when the command is finished. */
bool dispatch(firestarter_handle_t* h) {
    h->response_code = RESPONSE_CODE_OK;
    switch (h->cmd) {
        case CMD_READ: return eprom_read(h);
        case CMD_ERASE: return eprom_erase(h);
        case CMD_CHECK_CHIP_ID: return eprom_check_chip_id(h);
        default: return op_execute_simple_operation(h);
    }
}

/* The INIT step, the MAIN step for each block, the END step. An ERROR stops
 * it. The data frames of the host are not simulated: eprom_write() has no
 * gate of its own. */
void write_blocks(firestarter_handle_t* h, uint32_t start, const std::vector<uint8_t>& data) {
    const auto failed = [h]() { return h->response_code == RESPONSE_CODE_ERROR; };
    if (h->firestarter_operation_init) {
        h->firestarter_operation_init(h);
    }
#if PTEST_PERF
    ds::firestarter::perf::phase(ds::firestarter::perf::PHASE_TRANSFER);
#endif
    for (size_t at = 0; h->firestarter_operation_main && at < data.size() && !failed(); at += DATA_BUFFER_SIZE) {
        const size_t n = std::min<size_t>(data.size() - at, DATA_BUFFER_SIZE);
        h->address = start + (uint32_t)at;
        h->data_size = (uint32_t)n;
        memcpy(h->data_buffer, data.data() + at, n);
        h->firestarter_operation_main(h);
    }
#if PTEST_PERF
    ds::firestarter::perf::phase(ds::firestarter::perf::PHASE_END);
#endif
    if (!failed() && h->firestarter_operation_end) {
        h->firestarter_operation_end(h);
    }
}

/* What command_done() in firestarter.cpp does to the shield. */
void command_done() {
    rurp_chip_disable();
    rurp_write_to_register(CONTROL_REGISTER, 0x00);
    rurp_write_to_register(LEAST_SIGNIFICANT_BYTE, 0x00);
    rurp_write_to_register(MOST_SIGNIFICANT_BYTE, 0x00);
}

/* A liveness limit of the harness, not a datasheet rule. */
const uint32_t kMaxPasses = 1000000;

}  // namespace

namespace ds {
namespace firestarter {
namespace {

const Row* find(const std::string& chip) {
    for (const Row& row : kRows) {
        if (chip == row.name) {
            return &row;
        }
    }
    return nullptr;
}

const char* handler_file(uint8_t protocol) {
    switch (protocol) {
        case P05_PAGE_FLASH: return "src/proms/flash_5v_page.cpp";
        case P06_NOR_FLASH: return "src/proms/flash_nor_unlock.cpp";
        case P07_EPROM_28PIN:
        case P08_EPROM_32PIN:
        case P0B_EPROM_24PIN: return "src/proms/eprom.cpp";
        case P0D_EEPROM_28C: return "src/proms/eeprom_28c.cpp";
        case P10_INTEL_FLASH: return "src/proms/flash_intel.cpp";
        default: return "src/proms/sram.cpp";
    }
}

class Firestarter : public Programmer {
public:
    std::vector<Board*> boards() override {
        static RurpBoard boards[kShieldCount] = {RurpBoard(kShields[0]), RurpBoard(kShields[1]),
                                                 RurpBoard(kShields[2])};
        return {&boards[0], &boards[1], &boards[2]};
    }

    bool supports(const std::string& chip, ChipSupport* support) override {
        const Row* row = find(chip);
        if (row) {
            support->protocol = row->protocol;
            support->handler = handler_file(row->protocol);
        }
        return row != nullptr;
    }

    void reset(Board& board) override;
    Outcome run(const Request& request, const std::vector<uint8_t>& data) override;

#if PTEST_PERF
    std::string statistics() override { return perf::statistics(); }
#endif
};

const char* const kOperationName[OP_COUNT] = {"read",        "write",    "erase",      "chip_id",
                                              "lock_status", "sdp_lock", "sdp_unlock", "ram_test"};

/* The handle of a command, as the command decoder fills it from the frame
 * of the host. */
void fill_handle(firestarter_handle_t* h, const Row* row, const Request& request) {
    const uint16_t options = (uint16_t)((request.op == OP_ERASE ? row->erase_options : row->options) |
                                        (request.skip_sdp_unlock ? OPT_SKIP_SDP_UNLOCK : 0));
    memset(h, 0, sizeof(*h));
    h->protocol = row->protocol;
    h->cmd = command_of(request.op);
    h->pins = row->pins.pins;
    h->mem_size = row->pins.size;
    h->bus_config = bus_config_of(row->pins.bus);
    h->ctrl_flags = (uint16_t)(((options & OPT_CAN_ERASE) ? FLAG_CAN_ERASE : 0) |
                               ((options & OPT_SKIP_SDP_UNLOCK) ? FLAG_SKIP_SDP_UNLOCK : 0) |
                               ((options & OPT_UNLOCK_555) ? FLAG_UNLOCK_555 : 0) |
                               ((options & OPT_MARGIN_MODE) ? FLAG_MARGIN_MODE : 0) |
                               ((options & OPT_BOOT_BLOCKS) ? FLAG_BOOT_BLOCK_LOCKOUT : 0) |
                               (algorithm_code(options) << FLAG_ALGORITHM_SHIFT));
    h->vpp_mv = row->vpp_mv;
    h->pulse_delay = row->pulse_us;
    h->page_size = row->page_size;
    /* The host sends the ID of the row with each command, and the handlers
     * check it before a write or an erase. */
    h->chip_id = request.chip_id ? request.chip_id : row->chip_id;
    h->address = request.start;
    h->response_code = RESPONSE_CODE_OK;
}

void Firestarter::reset(Board& board) {
    g_shield = static_cast<RurpBoard*>(&board);
    power_on();
    using namespace fakeit;
    static SocketClock clock;
    ArduinoFakeReset();
    getArduinoFakeContext()->Instances->Function = &clock;
    g_serial.clear();
    g_ack = 0;
    When(OverloadedMethod(ArduinoFake(Serial), write, size_t(uint8_t))).AlwaysDo([](uint8_t b) -> size_t {
        PERF_CHARGE(P_SERIAL_WRITE);
        PERF_CHARGE(P_SERIAL_BYTE);
        g_serial.push_back(b);
        return 1;
    });
    When(OverloadedMethod(ArduinoFake(Serial), write, size_t(const uint8_t*, size_t)))
        .AlwaysDo([](const uint8_t* data, size_t count) -> size_t {
            PERF_CHARGE(P_SERIAL_WRITE);
            PERF_CHARGE_N(P_SERIAL_BYTE, count);
            g_serial.insert(g_serial.end(), data, data + count);
            return count;
        });
    When(Method(ArduinoFake(Serial), flush)).AlwaysReturn();
    /* The host answers "OK" each time that the firmware waits for it. */
    When(Method(ArduinoFake(Serial), available)).AlwaysDo([]() {
        PERF_CHARGE(P_SERIAL_READ);
        return 2;
    });
    When(Method(ArduinoFake(Serial), peek)).AlwaysDo([]() {
        PERF_CHARGE(P_SERIAL_READ);
        return (int)"OK"[g_ack % 2];
    });
    When(Method(ArduinoFake(Serial), read)).AlwaysDo([]() {
        PERF_CHARGE(P_SERIAL_READ);
        return (int)"OK"[g_ack++ % 2];
    });
#if PTEST_PERF
    perf::reset_test();
#endif
}

Outcome Firestarter::run(const Request& request, const std::vector<uint8_t>& data) {
    const Row* row = find(request.chip);
    if (!row) {
        throw Unsupported{"the chip database has no row for " + request.chip};
    }
    static firestarter_handle_t handle;
    firestarter_handle_t* h = &handle;
    fill_handle(h, row, request);
    g_shield->start_command(row->vpp_mv);
    g_serial.clear();
#if PTEST_PERF
    perf::begin_command(kOperationName[request.op]);
#endif

    Outcome out;
    configure_memory(h);
    if (h->response_code != RESPONSE_CODE_ERROR) {
        if (request.op == OP_WRITE) {
            write_blocks(h, request.start, data);
        } else {
            h->address = request.start;
            out.finished = false;
#if PTEST_PERF
            perf::phase(perf::PHASE_TRANSFER);
#endif
            for (uint32_t pass = 0; pass < kMaxPasses && !out.finished; pass++) {
                out.finished = dispatch(h);
            }
        }
    }
    out.failed = h->response_code == RESPONSE_CODE_ERROR || !out.finished;
    if (attached()) {
        attached()->finish(now_us());
    }
#if PTEST_PERF
    perf::phase(perf::PHASE_END);
#endif
    command_done();

    for (const Frame& f : frames()) {
        out.messages.push_back(f.id);
        if (f.id == MSG_DATA_CHUNK) {
            out.data.insert(out.data.end(), f.params.begin(), f.params.end());
        } else if (f.id == MSG_DATA_PROTECTION_STATUS && f.params.size() >= 2 && !out.has_lock_status) {
            out.has_lock_status = true;
            out.lock_raw = f.params[0];
            out.lock_decoded = f.params[1];
        }
    }
#if PTEST_PERF
    size_t bytes = request.op == OP_WRITE ? data.size() : 0;
    for (const Frame& f : frames()) {
        bytes += f.id == MSG_DATA_CHUNK ? f.params.size() : 0;
    }
    perf::end_command((uint32_t)bytes, out.failed);
#endif
    return out;
}

}  // namespace

#if PTEST_PERF
/* For the calibration program: the handle of a command on a chip of
 * rows.h, set up by configure_memory() on `board`, with no command run. */
firestarter_handle_t* calibration_handle(const std::string& chip, Operation op, Board& board) {
    const Row* row = find(chip);
    if (!row) {
        return nullptr;
    }
    programmer().reset(board);
    static firestarter_handle_t handle;
    Request request;
    request.chip = chip;
    request.op = op;
    fill_handle(&handle, row, request);
    g_shield->start_command(row->vpp_mv);
    configure_memory(&handle);
    return &handle;
}
#endif

}  // namespace firestarter

Programmer& programmer() {
    static firestarter::Firestarter instance;
    return instance;
}

}  // namespace ds
