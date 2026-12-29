// Saved replays: mods\WheelBridge\replays\*.wbreplay (ReplayEdit.h has the format). Part of
// Replay.inl; script thread.
std::wstring savedDir() { return g_dir + L"WheelBridge\\replays\\"; }
std::wstring savedPath(const std::string& name) { return savedDir() + widen(name.c_str()) + L".wbreplay"; }
// The list for the menu, newest first (the names begin with the date).
void listSaved(const std::string& pick = "") {
    std::vector<std::string> names;
    WIN32_FIND_DATAW f;
    const HANDLE h = FindFirstFileW((savedDir() + L"*.wbreplay").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            std::wstring s = f.cFileName;
            if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || s.size() < 10 || s.size() > 60 || _wcsicmp(s.c_str() + s.size() - 9, L".wbreplay") != 0) continue;
            s.resize(s.size() - 9);
            if (std::any_of(s.begin(), s.end(), [](wchar_t c) { return c < 32 || c > 126; })) continue;      // (the menu's letters)
            names.push_back(narrow(s.c_str()));
        } while (FindNextFileW(h, &f) && names.size() < 500);
        FindClose(h);
    }
    std::sort(names.rbegin(), names.rend());
    g_savedNames = names;
    const auto at = std::find(names.begin(), names.end(), pick);
    g_savedPick = at == names.end() ? std::clamp(g_savedPick, 0.0, std::max(0.0, double(names.size()) - 1)) : double(at - names.begin());
    g_profileRows = true;                              // (how far that row goes)
}
std::string picked() { return g_savedNames.empty() ? std::string() : g_savedNames[static_cast<size_t>(std::clamp<double>(std::lround(g_savedPick), 0, double(g_savedNames.size()) - 1))]; }

const char* saveReel(Natives& n, const Entity& veh) {
    Run& r = g_run;
    const bool on = r.show.on();
    const auto part = r.tape.part(g_cfg.replay.minutes * 60);
    if (!on && !part.ok) return "Drive a little first";
    wb::replay::Reel k;
    k.tape = film(); k.skies = filmSkies(); k.cars = r.file ? r.reel.cars : others::g_watch.all(); k.cuts = cuts();
    if (!on && r.file) { k.tape = r.tape; k.skies = r.skies; k.cars = others::g_watch.all(); k.cuts = r.cuts; }
    k.from = on ? r.show.allFrom() : part.from; k.to = on ? r.show.allTo() : part.to;
    k.in = on ? r.show.from() : r.partOut > r.partIn ? r.partIn : k.from; k.out = on ? r.show.to() : r.partOut > r.partIn ? r.partOut : k.to;
    k.model = others::modelOf(n, veh);
    const std::string data = wb::replay::writeReel(k);
    SYSTEMTIME t;
    GetLocalTime(&t);
    char name[64];
    const int s = static_cast<int>(std::lround(k.out - k.in));
    std::snprintf(name, sizeof name, "%04d-%02d-%02d %02d.%02d.%02d  %dm%02ds", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, s / 60, s % 60);
    CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
    CreateDirectoryW(savedDir().c_str(), nullptr);
    const std::wstring to = savedPath(name), tmp = to + L".tmp";
    const HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD did = 0;
    bool ok = h != INVALID_HANDLE_VALUE;
    if (ok) { ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &did, nullptr) && did == data.size(); CloseHandle(h); }
    ok = ok && MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING);
    if (!ok) { log(fmt(L"Replay: could not be saved (error %lu).", GetLastError())); DeleteFileW(tmp.c_str()); return "Could not save it"; }
    log(fmt(L"Replay: saved as %ls (%.1f MB, %d other cars).", to.c_str(), data.size() / 1048576.0, static_cast<int>(k.cars.size())));
    listSaved(name);
    return "Replay saved";
}
bool loadReel(const std::string& name) {
    const HANDLE h = CreateFileW(savedPath(name).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    std::string data;
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart <= static_cast<long long>(wb::replay::kFileMost);
    if (ok) {
        DWORD did = 0;
        data.resize(static_cast<size_t>(size.QuadPart));
        ok = ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &did, nullptr) && did == data.size();
    }
    CloseHandle(h);
    wb::replay::Reel k;
    if (!ok || !wb::replay::readReel(data, k)) { log(L"Replay: " + savedPath(name) + L" can't be read (broken, or from another version)."); return false; }
    g_run.reel = std::move(k);
    return true;
}
