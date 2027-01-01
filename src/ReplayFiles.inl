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
    k.parts = r.file && on ? r.reel.parts : ghost::partsOf(veh);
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

// ---------------------------------------------------------------------------
// The last drive in a file by itself, so that nothing is lost when the game closes or stops:
// every 20 seconds while you drive, and as soon as you stand. One name for it, written over;
// when another drive begins, the one before it is kept under a second name. Made and written
// by a thread of its own.
namespace autosave {
const char* const kLast = "Last drive (autosave)";
const char* const kBefore = "Drive before it (autosave)";
bool named(const std::string& s) { return s == kLast || s == kBefore; }
struct Job { wb::replay::Reel reel; int drive = 0; std::wstring shot; HMODULE self{}; };
std::mutex g_lock;
std::vector<std::unique_ptr<Job>> g_jobs;              // waiting: one for each drive at most
bool g_works = false;                                  // (under the lock)
std::atomic<bool> g_written{false};                    // the list has to be read again
int g_onDisk = 0;                                      // the worker's: which drive the file is of (0: one from before)
int g_drive = 1, g_savedDrive = 0;                     // the script's: the drive on the tape, and the one saved last
double g_savedEnd = -1, g_askedAt = -100, g_stoodAt = -1;

void writeOne(const Job& j) {
    const double began = hudSeconds();
    CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
    CreateDirectoryW(savedDir().c_str(), nullptr);
    const std::string data = wb::replay::writeReel(j.reel);
    if (j.drive != g_onDisk) {
        if (MoveFileExW(savedPath(kLast).c_str(), savedPath(kBefore).c_str(), MOVEFILE_REPLACE_EXISTING))
            for (const wchar_t* end : {L".wbcard", L".png"})
                if (!MoveFileExW(savedPart(kLast, end).c_str(), savedPart(kBefore, end).c_str(), MOVEFILE_REPLACE_EXISTING)) DeleteFileW(savedPart(kBefore, end).c_str());
    }
    if (!writeWhole(savedPath(kLast), data)) {
        static int said = 0;
        if (said++ < 3) log(fmt(L"Replay: the last drive could not be saved by itself (error %lu).", GetLastError()));
        return;
    }
    writeWhole(savedPart(kLast, L".wbcard"), wb::replay::writeFacts(reelFacts(j.reel)));
    if (!j.shot.empty()) CopyFileW(j.shot.c_str(), savedPart(kLast, L".png").c_str(), FALSE);
    if (j.drive != g_onDisk) log(fmt(L"Replay: the last drive is saved by itself (%.0f s, %.1f MB, %d parts of the car; %.0f ms).", j.reel.to - j.reel.from, data.size() / 1048576.0, static_cast<int>(j.reel.parts.size()), (hudSeconds() - began) * 1000));
    g_onDisk = j.drive;
    g_written.store(true);
}
DWORD WINAPI work(void* p) {
    const HMODULE self = static_cast<HMODULE>(p);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    for (;;) {
        std::unique_ptr<Job> j;
        { std::lock_guard<std::mutex> lock(g_lock); if (g_jobs.empty()) { g_works = false; break; } j = std::move(g_jobs.front()); g_jobs.erase(g_jobs.begin()); }
        writeOne(*j);
    }
    FreeLibraryAndExitThread(self, 0);
}
void send(wb::replay::Reel reel) {
    auto j = std::make_unique<Job>();
    j->reel = std::move(reel); j->drive = g_drive; j->shot = g_run.photo;
    g_savedDrive = g_drive; g_savedEnd = j->reel.to;
    std::lock_guard<std::mutex> lock(g_lock);
    for (auto& o : g_jobs) if (o->drive == j->drive) { o = std::move(j); return; }      // (a newer one of the same drive)
    if (g_jobs.size() < 4) g_jobs.push_back(std::move(j));
    if (g_works) return;
    HMODULE self{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&work), &self)) return;
    g_works = true;
    if (const HANDLE h = CreateThread(nullptr, 0, work, self, 0, nullptr)) CloseHandle(h);
    else { g_works = false; FreeLibrary(self); }
}
// What is still waiting (no thread could be made for it).
void drain() {
    for (;;) {
        std::unique_ptr<Job> j;
        { std::lock_guard<std::mutex> lock(g_lock); if (g_works || g_jobs.empty()) return; j = std::move(g_jobs.front()); g_jobs.erase(g_jobs.begin()); }
        writeOne(*j);
    }
}
// What is on the tape now, if it is a drive and not a few metres.
bool take(wb::replay::Reel& k) {
    Run& r = g_run;
    const auto part = r.tape.part(g_cfg.replay.minutes * 60);
    if (!part.ok || part.length() < 8 || !r.model) return false;
    if (g_savedDrive != g_drive) {
        double way = 0;
        for (size_t i = r.tape.before(part.from) + 1; i < r.tape.size() && way < 80; ++i) way += wb::cam::length(r.tape[i].pos - r.tape[i - 1].pos);
        if (way < 80) return false;
    }
    k.tape = r.tape; k.skies = r.skies; k.cars = others::g_watch.all(); k.cuts = r.cuts;
    k.from = k.in = part.from; k.to = k.out = part.to; k.model = r.model; k.parts = r.parts;
    return true;
}
bool wanted() { return g_cfg.replay.autosave && g_cfg.replay.keep; }
// The drive on the tape is over (the car was moved, or is another one): its last seconds too.
void ended(const wb::replay::Reel* k) {
    if (k && wanted()) send(*k);
    ++g_drive; g_savedEnd = -1; g_stoodAt = -1;
}
void tick(bool driving, float speed) {
    if (g_written.exchange(false)) listSaved(picked());
    if (!wanted() || !g_run.tape.size()) return;
    const double now = hudSeconds(), fresh = g_run.tape.end() - std::max(g_savedEnd, g_run.tape.start());
    if (!driving || std::fabs(speed) < 0.5) { if (g_stoodAt < 0) g_stoodAt = now; } else g_stoodAt = -1;
    const bool stands = g_stoodAt >= 0 && now - g_stoodAt > 2;
    if (now - g_askedAt < (stands ? 6 : 20) || fresh < 4) return;
    if (stands && g_savedDrive == g_drive) {          // nothing was driven since
        const auto part = g_run.tape.part(g_cfg.replay.minutes * 60);
        if (!part.ok || part.to - g_savedEnd < 0.5) return;
    }
    g_askedAt = now;
    wb::replay::Reel k;
    if (!take(k)) return;
    send(std::move(k));
    static int slow = 0;
    if (const double ms = (hudSeconds() - now) * 1000; ms > 12 && slow++ < 5) log(fmt(L"Replay: taking the drive for its file took %.0f ms.", ms));
}
// Wheel Bridge is being unloaded: what isn't in the file yet, now.
void flush() {
    if (wanted() && g_run.tape.size() && g_run.tape.end() - g_savedEnd > 3) { wb::replay::Reel k; if (take(k)) send(std::move(k)); }
    for (int i = 0; i < 300; ++i) { { std::lock_guard<std::mutex> lock(g_lock); if (!g_works) break; } Sleep(10); }
    drain();
}
}  // namespace autosave
