/*
 * The primitive costs of the ATmega328 boards (uno, uno328pb), in CPU
 * cycles. The board file defines cycles() for its clock, and includes this
 * file in its kPrimitives.
 */

    {P_CE, cycles(2)},
    {P_OE, cycles(2)},
    {P_LATCH_ENABLE, cycles(8)},
    {P_DATA_WRITE, cycles(12)},
    {P_DATA_OUTPUT, cycles(8)},
    {P_DATA_INPUT, cycles(8)},
    {P_DATA_READ, cycles(12)},
    {P_MICROS, cycles(45)},
    {P_MILLIS, cycles(25)},
    {P_WATCHDOG, cycles(6)},
    {P_HOST_GONE, cycles(6)},
    {P_SERIAL_WRITE, cycles(30)},
    {P_SERIAL_BYTE, 40.0},
    {P_SERIAL_READ, cycles(30)},
