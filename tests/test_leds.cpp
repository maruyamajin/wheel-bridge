// Logitech rev lights: which wheels take the command, the mask, the report.
#include "LogiLeds.h"

#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace wb;

int main() {
    // F8 12 wheels.
    for (uint16_t pid : {0xC29B, 0xC24F, 0xC260, 0xC266, 0xC267}) assert(logiLedKind(pid) == 1);
    // HID++ wheels: lights exist but not through this command.
    for (uint16_t pid : {0xC262, 0xC26D, 0xC26E}) assert(logiLedKind(pid) == 2);
    // No rev lights (G25, Driving Force GT, unknown).
    for (uint16_t pid : {0xC299, 0xC29A, 0x0000}) assert(logiLedKind(pid) == 0);

    // Ten steps -> five: each Logitech step lights with the first of its two.
    assert(logiMaskFrom10(0x000) == 0x00);
    assert(logiMaskFrom10(0x001) == 0x01);
    assert(logiMaskFrom10(0x003) == 0x01);
    assert(logiMaskFrom10(0x007) == 0x03);
    assert(logiMaskFrom10(0x01F) == 0x07);
    assert(logiMaskFrom10(0x0FF) == 0x0F);
    assert(logiMaskFrom10(0x1FF) == 0x1F);
    assert(logiMaskFrom10(0x3FF) == 0x1F);
    // Only the lit run from the first step counts.
    assert(logiMaskFrom10(0x002) == 0x00);

    // The report: ID 0, F8 12, mask, zeros, 01; padded to the device's length.
    uint8_t r[16];
    assert(logiLedReport(0x1F, r, 8) == 8);
    const uint8_t want[8] = {0x00, 0xF8, 0x12, 0x1F, 0x00, 0x00, 0x00, 0x01};
    for (int i = 0; i < 8; ++i) assert(r[i] == want[i]);
    assert(logiLedReport(0xFF, r, 16) == 16 && r[3] == 0x1F && r[15] == 0);   // mask kept to 5 bits
    assert(logiLedInterface(0x01, 0x04, 17) && logiLedInterface(0x01, 0x04, 8));          // the joystick: 16 + ID on a G923
    assert(!logiLedInterface(0xFFFD, 0xFD01, 64) && !logiLedInterface(0xFF43, 0x0602, 20));   // the vendor ones
    assert(!logiLedInterface(0x01, 0x04, 7));
    assert(logiLedReport(0x01, r, 7) == 0);                                  // too short for the command

    std::puts("leds: all tests passed");
    return 0;
}
