#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>

#include <algorithm>
#include <cwctype>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct Candidate { GUID instanceGuid{}; std::wstring name; };

BOOL CALLBACK enumerateCallback(const DIDEVICEINSTANCEW* instance, VOID* context) {
    auto* candidates = static_cast<std::vector<Candidate>*>(context);
    candidates->push_back({instance->guidInstance, instance->tszProductName});
    return DIENUM_CONTINUE;
}

std::wstring lower(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
    });
    return value;
}

bool isMoza(const Candidate& device) {
    const auto name = lower(device.name);
    return name.find(L"moza") != std::wstring::npos || name.find(L"mosa") != std::wstring::npos;
}

void printState(const DIJOYSTATE2& s) {
    const LONG axes[] = {s.lX, s.lY, s.lZ, s.lRx, s.lRy, s.lRz, s.rglSlider[0], s.rglSlider[1]};
    std::wcout << L"\rX=" << std::setw(5) << axes[0]
               << L" Y=" << std::setw(5) << axes[1]
               << L" Z=" << std::setw(5) << axes[2]
               << L" Rx=" << std::setw(5) << axes[3]
               << L" Ry=" << std::setw(5) << axes[4]
               << L" Rz=" << std::setw(5) << axes[5]
               << L" S0=" << std::setw(5) << axes[6]
               << L" S1=" << std::setw(5) << axes[7] << L" Buttons=";
    for (int i = 0; i < 32; ++i) if (s.rgbButtons[i] & 0x80) std::wcout << i << L",";
    std::wcout << L"        " << std::flush;
}
}

int wmain() {
    std::vector<Candidate> devices;
    IDirectInput8W* input = nullptr;
    if (FAILED(DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION,
                                  IID_IDirectInput8W, reinterpret_cast<void**>(&input), nullptr))) {
        std::wcerr << L"DirectInput initialization failed.\n";
        return 1;
    }
    input->EnumDevices(DI8DEVCLASS_GAMECTRL, enumerateCallback, &devices, DIEDFL_ATTACHEDONLY);
    std::wcout << L"Attached DirectInput controllers:\n";
    for (size_t i = 0; i < devices.size(); ++i)
        std::wcout << L"  [" << i << L"] " << devices[i].name << (isMoza(devices[i]) ? L"  <MOZA candidate>" : L"") << L"\n";

    auto it = std::find_if(devices.begin(), devices.end(), isMoza);
    if (it == devices.end()) {
        std::wcerr << L"No controller name containing MOZA was found. Check MOZA Pit House and device mode.\n";
        input->Release();
        return 2;
    }

    IDirectInputDevice8W* device = nullptr;
    if (FAILED(input->CreateDevice(it->instanceGuid, &device, nullptr)) ||
        FAILED(device->SetDataFormat(&c_dfDIJoystick2))) {
        std::wcerr << L"Could not open the MOZA candidate.\n";
        if (device) device->Release();
        input->Release();
        return 3;
    }
    HWND console = GetConsoleWindow();
    HRESULT coop = device->SetCooperativeLevel(console, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
    if (FAILED(coop) || FAILED(device->Acquire())) {
        std::wcerr << L"Could not acquire the device; close apps that have exclusive control and retry.\n";
        device->Release(); input->Release(); return 4;
    }
    std::wcout << L"\nReading " << it->name << L". Move the wheel, pedals, shifter; Ctrl+C stops.\n";
    while (true) {
        DIJOYSTATE2 state{};
        HRESULT hr = device->Poll();
        if (SUCCEEDED(hr)) hr = device->GetDeviceState(sizeof(state), &state);
        if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) device->Acquire();
        else if (SUCCEEDED(hr)) printState(state);
        Sleep(16);
    }
}
