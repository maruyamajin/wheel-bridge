// Loads ViceHook in cnf, a runtime that has no mods folder of its own. Part of Wheel Bridge.
//
// cnf.exe imports xinput1_4.dll, and Windows looks beside the program first, so this file in
// bin\ is loaded in the place of Windows' own. It changes no file of cnf or of the game:
//   1. it hands every XInput call on to Windows' own xinput1_4.dll;
//   2. it loads bin\mods\ViceHook.dll, which loads the .asi plugins beside it;
//   3. cnf maps the game itself, where the list of modules doesn't show it. ViceHook has a call for
//      such launchers, gameImageSet, which wants the game before its first code runs. So this
//      notices when the game's code has been made runnable, waits at its entry point, and tells;
//   4. cnf keeps the game's memory in blocks of up to 1 GB, where one VirtualQuery takes
//      milliseconds. ViceHook and its plugins get one that remembers a large block for a second,
//      and asks Windows about the page itself every time.
// What happened is in mods\WheelBridgeLoader.log. Take this file away to undo it.
//
// That cnf can be given mods this way, and that the slow VirtualQuery is what costs the frames,
// was found by scarlettdoppler (cnf-loader, GPL-3.0). This is code of our own.
// SPDX-License-Identifier: GPL-3.0-or-later
#include <windows.h>
#include <psapi.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
HMODULE g_self;
std::wstring g_mods, g_temp;                       // with a \ at the end, lower case
HANDLE g_ready;                                    // ViceHook is loaded, or won't be
HMODULE g_hook;

void say(const wchar_t* line, unsigned long long a = 0, unsigned long long b = 0) {
    wchar_t text[300];
    SYSTEMTIME t;
    GetLocalTime(&t);
    const int at = _snwprintf(text, 299, L"%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    const int len = _snwprintf(text + at, static_cast<size_t>(297 - at), line, a, b);
    const int end = len < 0 ? 297 : at + len;
    text[end] = L'\r'; text[end + 1] = L'\n';
    char out[900];
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, text, end + 2, out, sizeof out, nullptr, nullptr);
    const HANDLE f = CreateFileW((g_mods + L"WheelBridgeLoader.log").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD did = 0;
    WriteFile(f, out, static_cast<DWORD>(bytes), &did, nullptr);
    CloseHandle(f);
}
std::wstring lower(std::wstring s) { for (auto& c : s) c = static_cast<wchar_t>(towlower(c)); return s; }

// --- a program or DLL in memory ---
IMAGE_NT_HEADERS64* headers(uint8_t* base) {
    const auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0x40 || dos->e_lfanew > 0xE00) return nullptr;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    return nt->Signature == IMAGE_NT_SIGNATURE && nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC ? nt : nullptr;
}
// Another function in the place of the one it imports by that name. was: the one before.
int instead(uint8_t* base, const char* name, void* with, void** was) {
    const auto* nt = headers(base);
    if (!nt) return 0;
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return 0;
    int done = 0;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
        if (!d->OriginalFirstThunk) continue;
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal)) continue;
            if (std::strcmp(reinterpret_cast<const char*>(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name), name) != 0) continue;
            DWORD old = 0;
            if (!VirtualProtect(&slots->u1.Function, 8, PAGE_READWRITE, &old)) continue;
            if (was && !*was) *was = reinterpret_cast<void*>(slots->u1.Function);
            slots->u1.Function = reinterpret_cast<ULONGLONG>(with);
            VirtualProtect(&slots->u1.Function, 8, old, &old);
            ++done;
        }
    }
    return done;
}

// --- VirtualQuery for mods ---
struct Block { MEMORY_BASIC_INFORMATION is; uintptr_t from, to; ULONGLONG at; };
constexpr SIZE_T kLarge = 1 << 20;
constexpr ULONGLONG kKeepMs = 1000;
SRWLOCK g_lock = SRWLOCK_INIT;
Block g_blocks[48];
int g_next = 0;
std::atomic<unsigned long long> g_quick{0}, g_slow{0};

SIZE_T WINAPI query(LPCVOID address, PMEMORY_BASIC_INFORMATION out, SIZE_T size) {
    if (!out || size < sizeof *out) return VirtualQuery(address, out, size);
    const uintptr_t page = reinterpret_cast<uintptr_t>(address) & ~uintptr_t(0xFFF);
    const ULONGLONG now = GetTickCount64();
    Block b{};
    AcquireSRWLockShared(&g_lock);
    for (const Block& k : g_blocks) if (k.to > page && k.from <= page && now - k.at < kKeepMs) { b = k; break; }
    ReleaseSRWLockShared(&g_lock);
    if (b.to) {
        // Still there, and with the same protection? This page and the one behind it.
        PSAPI_WORKING_SET_EX_INFORMATION w[2] = {};
        w[0].VirtualAddress = reinterpret_cast<void*>(page);
        w[1].VirtualAddress = reinterpret_cast<void*>(page + 0x1000 < b.to ? page + 0x1000 : page);
        if (K32QueryWorkingSetEx(GetCurrentProcess(), w, sizeof w) && w[0].VirtualAttributes.Valid && w[1].VirtualAttributes.Valid &&
            w[0].VirtualAttributes.Win32Protection == b.is.Protect && w[1].VirtualAttributes.Win32Protection == b.is.Protect) {
            *out = b.is;
            out->BaseAddress = reinterpret_cast<void*>(page);
            out->RegionSize = b.to - page;
            g_quick.fetch_add(1, std::memory_order_relaxed);
            return sizeof *out;
        }
    }
    const SIZE_T did = VirtualQuery(address, out, size);
    g_slow.fetch_add(1, std::memory_order_relaxed);
    if (did && out->State == MEM_COMMIT && out->RegionSize >= kLarge && !(out->Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
        const uintptr_t from = reinterpret_cast<uintptr_t>(out->BaseAddress), to = from + out->RegionSize;
        AcquireSRWLockExclusive(&g_lock);
        int slot = -1;
        for (int i = 0; i < 48; ++i) if (g_blocks[i].to > from && g_blocks[i].from < to) { if (slot < 0) slot = i; g_blocks[i] = {}; }      // what was known of it is old now
        if (slot < 0) { slot = g_next; g_next = (g_next + 1) % 48; }
        g_blocks[slot] = {*out, from, to, now};
        ReleaseSRWLockExclusive(&g_lock);
    }
    return did;
}

// --- DLLs as they are loaded: the ones of the mods folder (and ViceHook's copies of them) get that VirtualQuery ---
struct Name { USHORT bytes, room; PWSTR text; };
struct Loaded { ULONG flags; const Name* path; const Name* name; PVOID base; ULONG size; };
void CALLBACK onLoad(ULONG reason, const Loaded* d, PVOID) {
    if (reason != 1 || !d || !d->path || !d->path->text) return;
    const std::wstring path = lower(std::wstring(d->path->text, d->path->bytes / 2));
    if (path.compare(0, g_mods.size(), g_mods) != 0 && (g_temp.empty() || path.compare(0, g_temp.size(), g_temp) != 0)) return;
    instead(static_cast<uint8_t*>(d->base), "VirtualQuery", reinterpret_cast<void*>(&query), nullptr);
}

// --- the game ---
uint8_t* const kGame = reinterpret_cast<uint8_t*>(0x140000000ull);
constexpr DWORD kGameLeast = 64u << 20;
using Protect = BOOL(WINAPI*)(LPVOID, SIZE_T, DWORD, PDWORD);
Protect g_protect;
std::atomic<bool> g_armed{false};
uint8_t g_was[14];
uint8_t* g_entry;
DWORD g_size;

bool runnable(const void* at) {
    MEMORY_BASIC_INFORMATION m{};
    return VirtualQuery(at, &m, sizeof m) && m.State == MEM_COMMIT && !(m.Protect & PAGE_GUARD) &&
           (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}
bool readable(const void* at) {
    MEMORY_BASIC_INFORMATION m{};
    return VirtualQuery(at, &m, sizeof m) && m.State == MEM_COMMIT && !(m.Protect & (PAGE_GUARD | PAGE_NOACCESS | PAGE_EXECUTE));
}
bool write(uint8_t* at, const uint8_t (&code)[14]) {
    DWORD old = 0;
    if (!VirtualProtect(at, sizeof code, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(at, code, sizeof code);
    VirtualProtect(at, sizeof code, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, sizeof code);
    return true;
}
extern "C" void wbAtEntry();
void arm() {
    if (reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)) == kGame || !readable(kGame)) return;
    const auto* nt = headers(kGame);
    if (!nt || nt->OptionalHeader.SizeOfImage < kGameLeast) return;
    uint8_t* const entry = kGame + nt->OptionalHeader.AddressOfEntryPoint;
    if (!runnable(entry) || g_armed.exchange(true)) return;
    g_entry = entry; g_size = nt->OptionalHeader.SizeOfImage;
    std::memcpy(g_was, entry, sizeof g_was);
    uint8_t jump[14] = {0xFF, 0x25, 0, 0, 0, 0};
    const auto to = reinterpret_cast<uint64_t>(&wbAtEntry);
    std::memcpy(jump + 6, &to, 8);
    write(entry, jump);
}
BOOL WINAPI protect(LPVOID at, SIZE_T size, DWORD how, PDWORD old) {
    const BOOL done = g_protect(at, size, how, old);
    if (done && (how & 0xF0) && static_cast<uint8_t*>(at) >= kGame && !g_armed.load()) {
        const DWORD error = GetLastError();
        arm();
        SetLastError(error);
    }
    return done;
}
// At the game's entry point, before any of its code: back where it was, and ViceHook is told.
extern "C" void* wbReached() {
    write(g_entry, g_was);
    WaitForSingleObject(g_ready, 20000);
    const auto set = g_hook ? reinterpret_cast<BOOL (*)(void*, uint64_t)>(reinterpret_cast<void*>(GetProcAddress(g_hook, "gameImageSet"))) : nullptr;
    if (!g_hook) say(L"the game begins, without ViceHook.");
    else if (!set) say(L"this ViceHook.dll is too old (it has no gameImageSet). Update it.");
    else if (set(kGame, g_size)) say(L"the game is at %llX (%llu MB); ViceHook was told.", reinterpret_cast<uint64_t>(kGame), g_size >> 20);
    else say(L"ViceHook didn't take the game; ViceHook.log says why.");
    return g_entry;
}

DWORD WINAPI load(LPVOID) {
    g_hook = LoadLibraryExW((g_mods + L"ViceHook.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (g_hook) say(L"ViceHook.dll loaded.");
    else say(L"ViceHook.dll would not load: Windows error %llu.", GetLastError());
    SetEvent(g_ready);
    // For the log: does the quick way work here?
    for (DWORD wait : {60000u, 240000u}) {
        Sleep(wait);
        say(L"memory checks so far: %llu quick, %llu by Windows.", g_quick.load(), g_slow.load());
    }
    return 0;
}

// --- XInput ---
FARPROC real(WORD ordinal) {
    static const HMODULE dll = [] {
        wchar_t path[MAX_PATH + 20];
        const UINT n = GetSystemDirectoryW(path, MAX_PATH);
        if (!n || n >= MAX_PATH) return HMODULE{};
        wcscpy(path + n, L"\\xinput1_4.dll");
        const HMODULE m = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return m == g_self ? HMODULE{} : m;
    }();
    return dll ? GetProcAddress(dll, MAKEINTRESOURCEA(ordinal)) : nullptr;
}
}  // namespace

asm(R"(
    .globl wbAtEntry
wbAtEntry:
    push %rcx
    push %rdx
    push %r8
    push %r9
    sub $0x28, %rsp
    call wbReached
    add $0x28, %rsp
    pop %r9
    pop %r8
    pop %rdx
    pop %rcx
    jmp *%rax
)");

// The same numbers as Windows' own; each takes at most five arguments, all whole numbers or addresses.
#define PASS(name, ordinal)                                                                                                \
    extern "C" ULONG_PTR WINAPI name(ULONG_PTR a, ULONG_PTR b, ULONG_PTR c, ULONG_PTR d, ULONG_PTR e) {                    \
        using F = ULONG_PTR(WINAPI*)(ULONG_PTR, ULONG_PTR, ULONG_PTR, ULONG_PTR, ULONG_PTR);                               \
        static const auto f = reinterpret_cast<F>(reinterpret_cast<void*>(real(ordinal)));                                 \
        return f ? f(a, b, c, d, e) : ERROR_DEVICE_NOT_CONNECTED;                                                          \
    }
PASS(wb2, 2) PASS(wb3, 3) PASS(wb4, 4) PASS(wb5, 5) PASS(wb7, 7) PASS(wb8, 8) PASS(wb10, 10)
PASS(wb100, 100) PASS(wb101, 101) PASS(wb102, 102) PASS(wb103, 103) PASS(wb104, 104) PASS(wb108, 108)

extern "C" BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    g_self = self;
    DisableThreadLibraryCalls(self);
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return TRUE;
    const std::wstring program = lower(path);
    if (program.size() < 8 || program.compare(program.size() - 8, 8, L"\\cnf.exe") != 0) return TRUE;      // only there
    n = GetModuleFileNameW(self, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return TRUE;
    const std::wstring own = path;
    g_mods = lower(own.substr(0, own.find_last_of(L'\\') + 1) + L"mods\\");
    if (GetFileAttributesW((g_mods + L"ViceHook.dll").c_str()) == INVALID_FILE_ATTRIBUTES) return TRUE;
    n = GetTempPathW(MAX_PATH, path);
    if (n && n < MAX_PATH) { wchar_t full[MAX_PATH]; const DWORD m = GetLongPathNameW(path, full, MAX_PATH); g_temp = lower(m && m < MAX_PATH ? full : path); }
    DeleteFileW((g_mods + L"WheelBridgeLoader.log").c_str());
    g_ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    void* was = nullptr;
    const int patched = instead(reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)), "VirtualProtect", reinterpret_cast<void*>(&protect), &was);
    if (!patched || !was || !g_ready) { say(L"this cnf is built differently (it imports no VirtualProtect): no mods."); return TRUE; }
    g_protect = reinterpret_cast<Protect>(was);
    using Register = LONG(NTAPI*)(ULONG, void(CALLBACK*)(ULONG, const Loaded*, PVOID), PVOID, PVOID*);
    static PVOID cookie;
    if (const auto reg = reinterpret_cast<Register>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrRegisterDllNotification")))) reg(0, onLoad, nullptr, &cookie);
    else say(L"Windows tells of no loaded DLLs: memory checks stay slow.");
    if (const HANDLE t = CreateThread(nullptr, 0, load, nullptr, 0, nullptr)) CloseHandle(t);
    return TRUE;
}
