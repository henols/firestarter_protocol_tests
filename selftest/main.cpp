/*
 * The self-tests of the test bench: the socket, the shield and the datasheet
 * models. A protocol test can only be as correct as these. Each model rule
 * that a baseline part can break has a reference test that a correct waveform
 * passes, and a negative test that makes the rule fire (docs/METHOD.md).
 */

#include <unity.h>

#include "../socket/socket.h"

void run_socket_tests(void);
void run_shield_tests(void);
void run_parts_tests(void);
void run_eprom27_tests(void);
void run_eprom27c_tests(void);
void run_eeprom28c_tests(void);
void run_page_flash_tests(void);
void run_nor_flash_tests(void);
void run_intel28f_tests(void);
void run_sram_tests(void);

void setUp(void) {}
void tearDown(void) { ds::detach(); }

int main() {
    UNITY_BEGIN();
    run_socket_tests();
    run_shield_tests();
    run_parts_tests();
    run_eprom27_tests();
    run_eprom27c_tests();
    run_eeprom28c_tests();
    run_page_flash_tests();
    run_nor_flash_tests();
    run_intel28f_tests();
    run_sram_tests();
    return UNITY_END();
}
