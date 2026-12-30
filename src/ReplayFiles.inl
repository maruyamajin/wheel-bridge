// Saved replays: mods\WheelBridge\replays\*.wbreplay (ReplayEdit.h has the format). Part of
// Replay.inl; script thread.
std::wstring savedDir() { return g_dir + L"WheelBridge\\replays\\"; }
std::wstring savedPath(const std::string& name) { return savedDir() + widen(name.c_str()) + L".wbreplay"; }
std::wstring savedPart(const std::string& name, const wchar_t* end) { return savedDir() + widen(name.c_str()) + end; }       // what the gallery keeps beside it
bool readWhole(const std::wstring& path, long long most, std::string& data) {
    const HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart <= most;
    if (ok) {
        DWORD did = 0;
        data.resize(static_cast<size_t>(size.QuadPart));
        ok = ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &did, nullptr) && did == data.size();
    }
    CloseHandle(h);
    return ok;
}
bool writeWhole(const std::wstring& to, const std::string& data) {
    const std::wstring tmp = to + L".tmp";
    const HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD did = 0;
    bool ok = h != INVALID_HANDLE_VALUE;
    if (ok) { ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &did, nullptr) && did == data.size() && FlushFileBuffers(h); CloseHandle(h); }
    if (std::string back; ok && !(readWhole(tmp, static_cast<long long>(data.size()), back) && back == data)) ok = false;      // what is there now is what was meant
    if (!(ok && MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING))) { const DWORD e = GetLastError(); DeleteFileW(tmp.c_str()); SetLastError(e); return false; }
    return true;
}
wb::replay::Facts reelFacts(const wb::replay::Reel& k) {
    wb::replay::Facts f = wb::replay::factsOf(k.tape, k.in, k.out);
    f.model = k.model;
    f.cars = static_cast<int>(k.cars.size());
    return f;
}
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

// Writes it, reads it back, and only then says so. An older one is never written over.
const char* writeReelFile(const wb::replay::Reel& k, const std::wstring& shot) {
    const std::string data = wb::replay::writeReel(k);
    if (wb::replay::Reel back; !wb::replay::readReel(data, back)) { log(L"Replay: not saved, it would not have been readable."); return "Could not save it"; }
    SYSTEMTIME t;
    GetLocalTime(&t);
    char name[64];
    const int s = static_cast<int>(std::lround(k.out - k.in));
    for (int again = 1; again < 50; ++again) {
        std::snprintf(name, sizeof name, again > 1 ? "%04d-%02d-%02d %02d.%02d.%02d  %dm%02ds %d" : "%04d-%02d-%02d %02d.%02d.%02d  %dm%02ds", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, s / 60, s % 60, again);
        if (GetFileAttributesW(savedPath(name).c_str()) == INVALID_FILE_ATTRIBUTES) break;
    }
    CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
    CreateDirectoryW(savedDir().c_str(), nullptr);
    const std::wstring to = savedPath(name);
    if (!writeWhole(to, data)) { const DWORD e = GetLastError(); log(fmt(L"Replay: could not be saved (error %lu).", e)); return e == ERROR_DISK_FULL || e == ERROR_HANDLE_DISK_FULL ? "Not saved: the disk is full" : "Could not save it"; }
    writeWhole(savedPart(name, L".wbcard"), wb::replay::writeFacts(reelFacts(k)));
    if (!shot.empty()) CopyFileW(shot.c_str(), savedPart(name, L".png").c_str(), TRUE);
    log(fmt(L"Replay: saved as %ls (%.1f MB, %d other cars).", to.c_str(), data.size() / 1048576.0, static_cast<int>(k.cars.size())));
    listSaved(name);
    return "Replay saved";
}
// Where the picture of a drive that is watched belongs.
std::wstring photoOf(bool saved) {
    const Run& r = g_run;
    if (!saved) return r.photo;
    return r.reel.id ? savedDir() + fmt(L"~early-%d.png", r.reel.id) : savedPart(r.reelName, L".png");
}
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
    return writeReelFile(k, photoOf(r.file && on));
}
bool readReelFile(const std::string& name, wb::replay::Reel& k) {
    std::string data;
    if (readWhole(savedPath(name), static_cast<long long>(wb::replay::kFileMost), data) && wb::replay::readReel(data, k)) return true;
    log(L"Replay: " + savedPath(name) + L" can't be read (broken, or from another version).");
    return false;
}
bool loadReel(const std::string& name) {
    wb::replay::Reel k;
    if (!readReelFile(name, k)) return false;
    g_run.reel = std::move(k);
    g_run.reel.id = 0;
    g_run.reelName = name;
    return true;
}
