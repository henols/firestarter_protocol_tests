/*
 * The virtual socket. It takes the levels that a board gives to the 32 socket
 * pins, finds the levels of the pins of the part through the datasheet pinout
 * of the part, and gives them to the datasheet model of the part (chips/).
 *
 * It knows no board, no firmware and no chip type.
 *
 * The socket models:
 *   - Write cycles: a write is the overlap of /CE low and /WE low with /OE
 *     high. The address is latched at the later falling edge of /CE or /WE,
 *     the data at the first rising edge.
 *   - Reads: the part drives D0..D7 only at the levels of
 *     Chip::outputs_enabled(). Else the bus floats and reads FFh.
 *   - Rules for every part: no high voltage on a pin where its datasheet does
 *     not allow it ("stray_hv"), VCC on while the part is used ("vcc_off"),
 *     and one driver on D0..D7 ("bus_contention").
 *   - Signals, not voltages: a pin is low, high, or at its high voltage
 *     (chip.h, enum Level). Each voltage is always correct.
 *   - Time: one virtual clock. The delays of the firmware advance it, and
 *     each data-bus read adds 1 us.
 *
 * The limit of the clock: code runs in zero time on the host, so the clock is
 * always EARLIER than the time on the board. A model can check a MINIMUM time
 * (a pulse width, a setup time, a write cycle before the next command). It
 * cannot check a MAXIMUM time that depends on how fast the controller runs
 * (for example the byte-load window t_BLC of a page write).
 */

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "board.h"
#include "chip.h"
#include "pinout.h"

namespace ds {

/* Thrown when a test cannot run on the board or with the programmer. The
 * runner ends the test as UNSUPPORTED. */
struct Unsupported {
    std::string reason;
};

/* Puts the part in the socket of the board, and sets the clock to 0. Throws
 * Unsupported when the board has no route that the part needs. */
void attach(Chip& chip, const Pinout& pinout, Board& board);

/* Takes the part out of the socket. Call it before the part or the board goes
 * out of scope. */
void detach();

/* The part in the socket, or nullptr. */
Chip* attached();

uint64_t now_us();
void elapse_us(uint64_t us);

/* The pin levels of the part now. */
Pins pins_now();

/* The last bus events before now, oldest first, one line each. */
std::vector<std::string> recent_cycles();

/* ---- For a board -------------------------------------------------------- */

/* A signal of the board changed. */
void board_changed();

/* The controller reads D0..D7 (1 us). */
uint8_t sample_data();

}  // namespace ds
