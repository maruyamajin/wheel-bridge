#pragma once
#include <string_view>
namespace wb {
inline bool extraHardware(std::wstring_view lowerName, unsigned vid, unsigned pid) {
    return (vid == 0x478A && pid == 0x7353) ||
           (vid == 0x102A && pid == 0x1888) ||
           lowerName.find(L"oddor-gear") != std::wstring_view::npos;
}
inline bool padBaseline(int reads, bool live, bool menu) {
    return reads <= 6 || !live || menu;
}
}
