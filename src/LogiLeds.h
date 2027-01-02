// Logitech wheel rev lights, for Wheel Bridge. Pure helpers (no Windows).
//
// Logitech's classic wheels (G27, G29, and the G923 for PlayStation/PC)
// take one 7-byte HID output command for their five rev-light steps:
// F8 12 <mask> 00 00 00 01. Bit 0 is the outer green pair, bit 4 the red
// centre; the lights are mirrored left and right. On Windows the report
// goes out with report ID 0 in front (8 bytes; 17 on a G923). Protocol facts from the
// Linux kernel's hid-lg4ff driver (the F8 12 command and the 5-bit mask) and
// from published G29 LED notes for Windows (the trailing 01).
// The G920 and the G923 for Xbox/PC speak Logitech's HID++ instead; they
// are not driven here.
#pragma once

#include <cstddef>
#include <cstdint>

namespace wb {

constexpr uint16_t kVidLogitech = 0x046D;

// 1: takes the F8 12 rev-light command. 2: has lights, but not this way
// (HID++ wheels). 0: no rev lights.
inline int logiLedKind(uint16_t pid) {
    switch (pid) {
        case 0xC29B:   // G27
        case 0xC24F:   // G29 (PlayStation 3 / PC mode)
        case 0xC260:   // G29 (PlayStation 4 mode)
        case 0xC266:   // G923 for PlayStation/PC
        case 0xC267:   // G923 for PlayStation/PC (other mode)
            return 1;
        case 0xC262:   // G920
        case 0xC26D:   // G923 for Xbox/PC
        case 0xC26E:   // G923 for Xbox/PC
            return 2;
        default:
            return 0;
    }
}

// The interface that takes the command is the joystick's own (generic desktop
// page, usage joystick). A G923 for PlayStation/PC has a second one with
// 64-byte reports (vendor page FFFD) that refuses it (issue #12, error 87);
// librecorsa's notes on the same wheel say the same.
inline bool logiLedInterface(uint16_t usagePage, uint16_t usage, size_t outLen) {
    return usagePage == 0x01 && (usage == 0x04 || usage == 0x05) && outLen >= 8 && outLen <= 64;
}

// Ten-step rev bar (bits 0-9 lit from the first) -> five Logitech steps.
// Each Logitech step covers two of ours; it lights with the first of them,
// so the lights move as early as on a 10-LED wheel.
inline uint8_t logiMaskFrom10(uint16_t mask10) {
    int lit = 0;
    while (lit < 10 && (mask10 >> lit) & 1u) ++lit;
    const int steps = (lit + 1) / 2;
    return static_cast<uint8_t>((1u << steps) - 1u);
}

// The output report: report ID 0, then the command. `out` must hold
// `size` bytes (the device's output report length, at least 8); the rest
// is zero. Returns the bytes to send, or 0 if `size` is too small.
inline size_t logiLedReport(uint8_t mask5, uint8_t* out, size_t size) {
    if (!out || size < 8) return 0;
    for (size_t i = 0; i < size; ++i) out[i] = 0;
    out[1] = 0xF8;
    out[2] = 0x12;
    out[3] = static_cast<uint8_t>(mask5 & 0x1F);
    out[7] = 0x01;
    return size;
}

}  // namespace wb
