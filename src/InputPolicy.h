#pragma once
#include <cstdint>
#include <string_view>
namespace wb {
// Sim racing devices whose USB name may not say what they are. VNM's ids are
// from its firmware list, most others from JacKeTUs/simracing-hwdb. 0x0483 is
// the chip maker's, so never match it alone. On Linux the pedals and handbrakes
// also need a line in packaging/linux/70-sim-racing.rules (a test compares them).
enum class SimDevice { None, Shifter, Handbrake, Pedals, Buttons };
struct SimDeviceId { unsigned vid, pid; SimDevice kind; };
constexpr SimDeviceId kSimDevices[] = {
    {0x0483, 0xA3D7, SimDevice::Shifter},     // VNM shifter
    {0x0483, 0xA3D8, SimDevice::Shifter},     // VNM sequential shifter
    {0x0483, 0xA3DE, SimDevice::Handbrake},   // VNM handbrake
    {0x0483, 0xA3DF, SimDevice::Pedals},      // VNM pedals v1
    {0x0483, 0xA4A8, SimDevice::Pedals},      // VNM pedals v2
    {0x0483, 0xA3DC, SimDevice::Buttons},     // VNM button box
    {0x0483, 0xA3D9, SimDevice::Buttons},     // VNM steering wheels
    {0x0483, 0xA3DA, SimDevice::Buttons},
    {0x0483, 0xA49D, SimDevice::Buttons},
    {0x3670, 0x0A04, SimDevice::Handbrake},   // Simagic TB-RS
    {0x0483, 0x0530, SimDevice::Handbrake},   // Simagic TB-1
    {0x0EB7, 0x1A93, SimDevice::Handbrake},   // Fanatec ClubSport
    {0x10C4, 0x8B82, SimDevice::Handbrake},   // Heusinkveld
    {0x30B7, 0x1002, SimDevice::Handbrake},   // Heusinkveld v2
    {0x04D8, 0xE760, SimDevice::Handbrake},   // Sim-Lab XB1
    {0x0EB7, 0x1A92, SimDevice::Shifter},     // Fanatec ClubSport
    {0xA020, 0x3142, SimDevice::Shifter},     // Heusinkveld sequential
    {0x2433, 0xF100, SimDevice::Pedals},      // Asetek Invicta
    {0x2433, 0xF101, SimDevice::Pedals},      // Asetek Forte
    {0x3416, 0x1018, SimDevice::Pedals},      // Cammus CP5
    {0x3416, 0x1019, SimDevice::Pedals},      // Cammus LC100
    {0x0EB7, 0x6204, SimDevice::Pedals},      // Fanatec CSL Elite LC
    {0x0EB7, 0x6205, SimDevice::Pedals},      // Fanatec CSL
    {0x0EB7, 0x6206, SimDevice::Pedals},      // Fanatec CSL Elite v2
    {0x30B7, 0x1001, SimDevice::Pedals},      // Heusinkveld Sprint
    {0x30B7, 0x1003, SimDevice::Pedals},      // Heusinkveld Ultimate
    {0x1DD2, 0x100C, SimDevice::Pedals},      // Leo Bodnar
    {0x1DD2, 0x22D0, SimDevice::Pedals},      // Leo Bodnar load cell
    {0x046D, 0xC277, SimDevice::Pedals},      // Logitech RS
    {0x11FF, 0xA301, SimDevice::Pedals},      // PXN A30
    {0x1209, 0x3115, SimDevice::Pedals},      // Simgrade VX-Pro
    {0x2497, 0x5757, SimDevice::Pedals},      // SIMJACK Pro
    {0xCAFE, 0xA301, SimDevice::Pedals},      // Simnet SP
    {0x5487, 0x5401, SimDevice::Pedals},      // SimRuito
    {0xDDFD, 0x5008, SimDevice::Pedals},      // Simsonn
    {0xDDFD, 0x6011, SimDevice::Pedals},      // Simsonn Plus X
    {0xDDFD, 0x6012, SimDevice::Pedals},      // Simsonn Pro X Ultra
    {0x03EB, 0x2406, SimDevice::Pedals},      // SIMTRECS ProPedal GT
    {0x044F, 0xB371, SimDevice::Pedals},      // Thrustmaster T-LCM
    {0x0483, 0xA3BE, SimDevice::Pedals},      // VRS DirectForce Pro
};
inline SimDevice simDevice(unsigned vid, unsigned pid) {
    for (const SimDeviceId& d : kSimDevices) if (d.vid == vid && d.pid == pid) return d.kind;
    return SimDevice::None;
}

// A wheel, the [Profile.<brand>] it uses, and whether it can hurt at full force.
struct WheelId { uint16_t vid, pid; const wchar_t* profile; bool strong = false; };
// Bases whose pedals are often another maker's, on USB. Ids from
// JacKeTUs/linux-steering-wheels and the Linux kernel. Pid 0 is not used here:
// several of these vendor ids are shared.
constexpr WheelId kSimWheels[] = {
    {0x16D0, 0x0D5A, L"Simucube", true},     // 1
    {0x16D0, 0x0D61, L"Simucube", true},     // 2 Sport
    {0x16D0, 0x0D60, L"Simucube", true},     // 2 Pro
    {0x16D0, 0x0D5F, L"Simucube", true},     // 2 Ultimate
    {0x2433, 0xF300, L"Asetek", true},       // Invicta
    {0x2433, 0xF301, L"Asetek", true},       // Forte
    {0x2433, 0xF303, L"Asetek", true},       // La Prima
    {0x2433, 0xF306, L"Asetek", true},       // Tony Kanaan
    {0x3416, 0x0301, L"Cammus", true},       // C5
    {0x3416, 0x0302, L"Cammus", true},       // C12
    {0x0483, 0xA355, L"VRS", true},          // DirectForce Pro
    {0x0483, 0xA44C, L"VRS", true},          // R295
    {0x0483, 0x0522, L"Simagic", true},      // M10, Alpha Mini, Alpha, Alpha Ultimate
    {0x3670, 0x0500, L"Simagic", true},      // EVO Sport
    {0x3670, 0x0501, L"Simagic", true},      // EVO
    {0x3670, 0x0502, L"Simagic", true},      // EVO Pro
    {0x36E6, 0x400D, L"PXN", true},          // VD4
    {0x36E6, 0x400F, L"PXN", true},          // VD6
    {0x11FF, 0x1212, L"PXN", true},          // V12
    {0x11FF, 0x1112, L"PXN", true},          // V12 Lite
    {0x11FF, 0x1211, L"PXN", true},          // V12 Lite, second id
    {0x11FF, 0x3245, L"PXN"},                // V10
    {0x11FF, 0x2141, L"PXN"},                // Lite Star GT987
    {0x0079, 0x1864, L"PXN"},                // V900, also sold as Superdrive SV-750
    {0x1FC9, 0x804C, L"AccuForce", true},    // SimXperience AccuForce Pro
    {0x045B, 0x59D7, L"FFBeast", true},
    {0x1209, 0xFFB0, L"OpenFFBoard", true},
    {0xF055, 0x0FFB, L"MMOS", true},
};
inline const WheelId* simWheel(unsigned vid, unsigned pid) {
    for (const WheelId& w : kSimWheels) if (w.vid == vid && w.pid == pid) return &w;
    return nullptr;
}
inline bool simWheelProfile(std::wstring_view profile) {
    for (const WheelId& w : kSimWheels) if (profile == w.profile) return true;
    return false;
}

// A wheel that is not listed: a force feedback device whose maker or name says
// wheel. Only used when no listed wheel is connected. Force feedback leaves out
// ordinary pads, pedals, shifters and button boxes; the names leave out flight
// sticks, virtual devices and rumble pads. Null: not a wheel.
inline const wchar_t* unlistedWheel(std::wstring_view lowerName, unsigned vid, unsigned pid, bool forceFeedback, bool drivingType) {
    if (!forceFeedback || vid == 0x045E || vid == 0x054C || simDevice(vid, pid) != SimDevice::None) return nullptr;
    auto has = [&](const wchar_t* k) { return lowerName.find(k) != std::wstring_view::npos; };
    const bool wheelName = has(L"wheel") || has(L"racing base");
    for (const wchar_t* k : {L"vjoy", L"virtual", L"joystick", L"yoke", L"rudder", L"flight", L"stick", L"gamepad", L"game pad",
                             L"shifter", L"handbrake", L"button box"})
        if (has(k)) return nullptr;
    if (!wheelName && (has(L"pedal") || has(L"controller"))) return nullptr;
    struct Hint { const wchar_t* key; unsigned vid; const wchar_t* profile; };
    static constexpr Hint kHints[] = {
        {L"pxn", 0x36E6, L"PXN"}, {L"lite star", 0, L"PXN"}, {L"simagic", 0x3670, L"Simagic"},
        {L"cammus", 0x3416, L"Cammus"}, {L"asetek", 0x2433, L"Asetek"}, {L"simucube", 0, L"Simucube"},
        {L"directforce", 0, L"VRS"}, {L"accuforce", 0, L"AccuForce"},
    };
    for (const Hint& h : kHints) if (has(h.key) || (h.vid && h.vid == vid)) return h.profile;
    return wheelName || drivingType || has(L"conspit") || has(L"direct drive") ? L"Generic" : nullptr;
}

inline bool extraHardware(std::wstring_view lowerName, unsigned vid, unsigned pid) {
    const SimDevice kind = simDevice(vid, pid);
    if (kind != SimDevice::None) return kind != SimDevice::Pedals;
    return (vid == 0x478A && pid == 0x7353) ||
           (vid == 0x102A && pid == 0x1888) ||
           lowerName.find(L"oddor-gear") != std::wstring_view::npos;
}
// Windows can list a controller and never give a new reading of it (a PlayStation
// pad whose mode another program changed). Alive once a button was pressed or a
// stick or trigger moved well away from the first steady reading.
struct PadAlive {
    const void* device = nullptr;
    int reads = 0;
    long first[6]{};
    unsigned long long buttons = 0;
    bool alive = false;
    bool step(const void* dev, const long (&axes)[6], unsigned long long held) {   // true when it has just come alive
        if (dev != device) { *this = PadAlive{}; device = dev; }
        if (++reads <= 6) {
            for (int i = 0; i < 6; ++i) first[i] = axes[i];
            buttons = held;
            return false;
        }
        if (alive) return false;
        alive = (held & ~buttons) != 0;
        for (int i = 0; i < 6; ++i) alive = alive || (axes[i] > first[i] ? axes[i] - first[i] : first[i] - axes[i]) > 6500;
        buttons = held;
        return alive;
    }
};

inline bool padBaseline(int reads, bool live, bool menu) {
    return reads <= 6 || !live || menu;
}
}
