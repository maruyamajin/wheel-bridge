// The menu side of Profiles.h: the Profiles page, the files, applying one and
// typing a name. Script thread only.
namespace profiles {
using wb::profile::Values;
constexpr int kUse = 1000;            // Run action: kUse + i uses profile i (ready-made first)
enum Act { kNew = 900, kSaveOver, kRename, kDelete };

std::vector<wb::profile::File> mine;  // your own, by name
std::string& active = g_profileActive;   // the one last used or saved ("" none)
std::vector<std::string> labels;      // the rows' text (reserved once, so it stays put)
bool& rebuild = g_profileRows;           // the page's rows changed: made again before the next draw
int selectAct = 0;                    // then select this row
uint64_t deleteAsked = 0;
bool naming = false, namingFresh = false;
std::string typed;
bool manualWaits = false;             // manual gears wanted, but nothing to shift with yet
const char* const kLast = "My last settings";

int count() { return wb::profile::kReadyCount + static_cast<int>(mine.size()); }
std::string nameOf(int i) { return i < wb::profile::kReadyCount ? wb::profile::kReady[i].name : mine[i - wb::profile::kReadyCount].name; }
int find(const std::string& name) {
    for (int i = 0; i < count(); ++i) if (wb::profile::sameName(nameOf(i), name)) return i;
    return -1;
}
int activeMine() { const int i = active.empty() ? -1 : find(active); return i >= wb::profile::kReadyCount ? i - wb::profile::kReadyCount : -1; }

std::wstring dir() { return g_dir + L"WheelBridge\\profiles\\"; }
std::wstring pathOf(const std::string& name) { return dir() + widen(wb::profile::fileStem(name).c_str()) + L".ini"; }

void sortMine() { std::sort(mine.begin(), mine.end(), [](const auto& a, const auto& b) { return wb::profile::before(a.name, b.name); }); }

// Written beside it first, so a full disk or a crash never leaves half a profile.
bool store(const wb::profile::File& f) {
    CreateDirectoryW((g_dir + L"WheelBridge").c_str(), nullptr);
    CreateDirectoryW(dir().c_str(), nullptr);
    const std::string text = wb::profile::write(f);
    const std::wstring to = pathOf(f.name), tmp = to + L".tmp";
    HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD n = 0;
    bool ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
        ok = WriteFile(h, text.data(), static_cast<DWORD>(text.size()), &n, nullptr) && n == text.size();
        CloseHandle(h);
    }
    ok = ok && MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING);
    if (!ok) { DeleteFileW(tmp.c_str()); log(fmt(L"Profile '%hs' could not be saved (error %lu).", f.name.c_str(), GetLastError())); }
    return ok;
}

void load() {
    mine.clear();
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir() + L"*.ini").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring file = fd.cFileName;
            if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.nFileSizeHigh || fd.nFileSizeLow > 65536 || file.size() < 5 ||
                _wcsicmp(file.c_str() + file.size() - 4, L".ini") != 0) continue;
            HANDLE f = CreateFileW((dir() + file).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f == INVALID_HANDLE_VALUE) continue;
            std::string text(fd.nFileSizeLow, '\0'); DWORD n = 0;
            const bool ok = ReadFile(f, text.data(), static_cast<DWORD>(text.size()), &n, nullptr) != FALSE;
            CloseHandle(f);
            text.resize(n);
            wb::profile::File p;
            const std::wstring stem = file.substr(0, file.size() - 4);
            if (!ok || !wb::profile::read(text, narrow(stem.substr(0, 60).c_str()), p)) { log(fmt(L"Profile file %ls is not a Wheel Bridge profile; left alone.", file.c_str())); continue; }
            // A file someone renamed or copied: its file name wins, so two never share one.
            if (_wcsicmp(pathOf(p.name).c_str(), (dir() + file).c_str()) != 0) {
                const std::string fromFile = wb::profile::cleanName(narrow(stem.substr(0, 60).c_str()));
                if (fromFile.empty() || _wcsicmp(pathOf(fromFile).c_str(), (dir() + file).c_str()) != 0) {
                    log(fmt(L"Profile file %ls: rename it with plain letters and numbers (up to %d) to use it.", file.c_str(), static_cast<int>(wb::profile::kNameMax)));
                    continue;
                }
                p.name = fromFile;
            }
            if (find(p.name) >= 0) { log(fmt(L"Profile file %ls has the name of a ready-made profile; rename it to use it.", file.c_str())); continue; }
            mine.push_back(std::move(p));
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    sortMine();
    const std::wstring was = iniString(L"Menu", L"Profile", L"");
    active = narrow(was.substr(0, 60).c_str());
    if (find(active) < 0) active.clear();
    log(fmt(L"Profiles: %d of your own in %ls%hs%hs.", static_cast<int>(mine.size()), dir().c_str(), active.empty() ? "" : "; in use: ", active.c_str()));
}

void setActive(const std::string& name) {
    active = name;
    iniWrite(L"Menu", L"Profile", name.empty() ? nullptr : widen(name.c_str()).c_str(), iniFile().c_str());
}

// The settings a profile holds, as the menu has them now.
std::string keyOf(const Item& it) {
    if ((it.kind != ItemKind::Number && it.kind != ItemKind::Toggle) || !it.section || !it.section[0] || !it.key) return {};
    if (it.kind == ItemKind::Number ? !it.value : !it.flag) return {};
    const std::string k = narrow(it.section) + "." + narrow(it.key);
    return wb::profile::belongs(k) ? k : std::string();
}
double shown(const Item& it) { return it.kind == ItemKind::Toggle ? (*it.flag ? 1.0 : 0.0) : *it.value * it.scale; }
Values current() {
    Values v;
    for (const Item& it : g_items) if (const std::string k = keyOf(it); !k.empty()) v[k] = shown(it);
    return v;
}

// Something to change gear with: shift buttons (wheel, shifter, key or
// controller combo) or at least first and second on an H-pattern.
bool canShift() {
    const Config& c = g_cfg;
    auto has = [&](int button, int fn) { return button >= 0 || c.binds.alt[fn] >= 0 || c.binds.key[fn] > 0 || c.binds.pad[fn] >= 0; };
    return (has(c.gear.upButton, wb::bind::kShiftUp) && has(c.gear.downButton, wb::bind::kShiftDown)) || (c.shifterGear[1] >= 0 && c.shifterGear[2] >= 0);
}

// What profile i sets on this PC.
Values valuesOf(int i) {
    Values v = i < wb::profile::kReadyCount ? wb::profile::ready(i, g_cfg.wheelRotation) : mine[i - wb::profile::kReadyCount].values;
    if (auto m = v.find("Gearbox.Manual"); m != v.end() && m->second > 0.5 && !canShift()) m->second = 0;
    return v;
}
// Every setting it holds is as it says (other settings don't count).
bool matches(const Values& v) {
    for (const Item& it : g_items) {
        const std::string k = keyOf(it);
        const auto at = k.empty() ? v.end() : v.find(k);
        if (at == v.end()) continue;
        const double want = it.kind == ItemKind::Toggle ? (at->second > 0.5 ? 1.0 : 0.0) : std::clamp(at->second, it.lo, it.hi);
        if (std::fabs(shown(it) - want) > std::pow(10.0, -it.decimals) * 0.51) return false;
    }
    return true;
}

void apply(const Values& v) {
    if (const auto p = v.find("Feel.Preset"); p != v.end()) {
        const int preset = std::clamp(static_cast<int>(std::lround(p->second)), 0, kPresetCount - 1);
        if (preset != static_cast<int>(g_cfg.feelPreset)) { savePresetValues(); selectPreset(preset); }
    }
    std::lock_guard<std::mutex> lock(g_cfgLock);
    for (Item& it : g_items) {
        if (it.value == &g_cfg.feelPreset) continue;       // done above
        const std::string k = keyOf(it);                   // [Preset.<name>] rows have the new preset's name by now
        const auto at = k.empty() ? v.end() : v.find(k);
        if (at == v.end()) continue;
        if (it.kind == ItemKind::Toggle) *it.flag = at->second > 0.5;
        else *it.value = std::clamp(at->second, it.lo, it.hi) / it.scale;
    }
    g_menuDirty = true;
}

bool parked() { return !g_driving.load() || !(std::fabs(g_speedMs.load()) > 1.5f); }

// Settings that no profile has are kept in "My last settings" first, so trying
// one never loses what you had.
void keepCurrent() {
    const int i = active.empty() ? -1 : find(active);
    if (i >= 0 && matches(valuesOf(i))) return;
    wb::profile::File f{kLast, current()};
    if (!store(f)) return;
    if (const int at = find(kLast); at >= 0) mine[at - wb::profile::kReadyCount].values = f.values;
    else { mine.push_back(f); sortMine(); }
    rebuild = true;
}

bool use(int i, bool keep = true) {
    if (i < 0 || i >= count()) return false;
    if (!parked()) { toast("Stop the car first"); return false; }
    const std::string name = nameOf(i);
    const Values v = valuesOf(i);         // before keepCurrent, which can replace this very one
    const Values raw = i < wb::profile::kReadyCount ? wb::profile::ready(i, 900) : mine[i - wb::profile::kReadyCount].values;
    const auto gears = raw.find("Gearbox.Manual");
    const bool wantsManual = gears != raw.end() && gears->second > 0.5;
    if (keep) keepCurrent();
    apply(v);
    setActive(name == kLast && keep ? std::string() : name);
    manualWaits = wantsManual && !canShift();
    log(fmt(L"Profile '%hs' in use%ls.", name.c_str(), manualWaits ? L" (automatic gears until shift buttons are mapped)" : L""));
    toast(manualWaits ? (name + ": map Shift up and Shift down for manual").c_str() : (name + " in use").c_str());
    rebuild = true; selectAct = 0;
    return true;
}

void beginNaming(const std::string& from) { naming = true; namingFresh = true; typed = from; }

void saveNew() {
    std::vector<std::string> taken;
    for (const auto& f : mine) taken.push_back(f.name);
    wb::profile::File f{wb::profile::freeName("", taken), current()};
    if (!store(f)) { toast("Could not save the profile"); return; }
    mine.push_back(f); sortMine(); setActive(f.name);
    log(fmt(L"Profile '%hs' saved (%d settings).", f.name.c_str(), static_cast<int>(f.values.size())));
    rebuild = true; selectAct = kRename;
    beginNaming(f.name);
}
void saveOver() {
    const int i = activeMine();
    if (i < 0) return;
    wb::profile::File f{mine[i].name, current()};
    if (!store(f)) { toast("Could not save the profile"); return; }
    mine[i] = f;
    toast((f.name + " saved").c_str());
}
void finishNaming(bool keep) {
    naming = false;
    const int i = activeMine();
    const std::string want = wb::profile::cleanName(typed);
    if (!keep || i < 0 || want.empty() || want == mine[i].name) return;
    std::vector<std::string> taken;
    for (int k = 0; k < static_cast<int>(mine.size()); ++k) if (k != i) taken.push_back(mine[k].name);
    wb::profile::File f = mine[i];
    const std::wstring old = pathOf(f.name);
    f.name = wb::profile::freeName(want, taken);
    if (!store(f)) { toast("Could not rename it"); return; }
    if (_wcsicmp(old.c_str(), pathOf(f.name).c_str()) != 0) DeleteFileW(old.c_str());
    mine[i] = f; sortMine(); setActive(f.name);
    rebuild = true; selectAct = kRename;
    toast((f.name + " saved").c_str());
}
void remove() {
    const int i = activeMine();
    if (i < 0) return;
    const uint64_t now = GetTickCount64();
    if (!deleteAsked || now - deleteAsked > 5000) { deleteAsked = now; return; }
    deleteAsked = 0;
    const std::string name = mine[i].name;
    if (!DeleteFileW(pathOf(name).c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) { toast("Could not delete it"); return; }
    mine.erase(mine.begin() + i); setActive("");
    log(fmt(L"Profile '%hs' deleted.", name.c_str()));
    toast((name + " deleted. Your settings stay").c_str());
    rebuild = true; selectAct = kNew;
}

bool run(int action) {
    if (action >= kUse) { use(action - kUse); return true; }
    switch (action) {
        case kNew: saveNew(); return true;
        case kSaveOver: saveOver(); return true;
        case kRename: if (const int i = activeMine(); i >= 0) beginNaming(mine[i].name); return true;
        case kDelete: remove(); return true;
        default: return false;
    }
}

// The page's rows, at the end of g_items (so no other row moves when they change).
void addRows() {
    labels.clear();
    labels.reserve(mine.size() + 4);
    auto sub = [](const char* l) { g_items.push_back(Item{ItemKind::Sub, l, nullptr, nullptr, nullptr, nullptr, nullptr, 1, 0, 0, 0, "", 0}); };
    auto row = [](const char* l, int act, const char* help) {
        g_items.push_back(Item{ItemKind::Run, l, nullptr, nullptr, nullptr, nullptr, nullptr, 1, 0, 0, 0, "", 0, act, help});
    };
    g_items.push_back(Item{ItemKind::Header, "Profiles", nullptr, nullptr, nullptr, nullptr, nullptr, 1, 0, 0, 0, "", 0});
    sub("Ready-made");
    for (int i = 0; i < wb::profile::kReadyCount; ++i) row(wb::profile::kReady[i].name, kUse + i, wb::profile::kReady[i].help);
    sub("Your profiles");
    row("Save my settings as a new profile", kNew, "Keeps how the car drives and feels now under a name of its own. As many as you like. Buttons, pedals, strength and wheel rotation are not part of a profile: they stay the same in all of them.");
    for (size_t i = 0; i < mine.size(); ++i) {
        labels.push_back(mine[i].name);
        row(labels.back().c_str(), kUse + wb::profile::kReadyCount + static_cast<int>(i),
            mine[i].name == kLast ? "What you had before you last switched, kept by itself. Use it to go back."
                                  : "Your own profile. Use it, then you can save changes to it, rename it or delete it below.");
    }
    if (const int i = activeMine(); i >= 0) {
        labels.push_back("In use: " + mine[i].name);
        sub(labels.back().c_str());
        row("Save changes to it", kSaveOver, "Puts your settings as they are now into this profile.");
        row("Rename it", kRename, "Type a new name on the keyboard, then Enter.");
        row("Delete it", kDelete, "Deletes the profile's file. Your settings stay as they are. Press twice.");
    }
}

std::string rowText(const Item& it) {
    if (it.action >= kUse) {
        const int i = it.action - kUse;
        if (i >= count() || active.empty() || !wb::profile::sameName(nameOf(i), active)) return "";
        return matches(valuesOf(i)) ? "In use" : "In use, changed";
    }
    if (it.action == kRename && naming) return typed + (GetTickCount64() / 400 % 2 ? "_" : " ");
    if (it.action == kDelete && deleteAsked && GetTickCount64() - deleteAsked < 5000) return "Press again to delete";
    return "";
}

// The button: the next one in the list, after the last the first again.
void next() {
    const int i = active.empty() ? -1 : find(active);
    use((i + 1) % count());
}

// Before each draw: new rows when they changed, and manual gears once there is
// something to shift with.
void tick() {
    if (!g_menuOpen && naming) finishNaming(true);
    if (manualWaits && g_learning < 0 && g_wizardStep < 0 && canShift()) {
        manualWaits = false;
        { std::lock_guard<std::mutex> lock(g_cfgLock); g_cfg.gear.manual = true; }
        g_menuDirty = true;
        toast("Manual gears on");
    }
    if (!rebuild) return;
    rebuild = false;
    const int act = selectAct ? selectAct : g_items[g_menuSel].kind == ItemKind::Run ? g_items[g_menuSel].action : 0;
    const std::string was = g_items[g_menuSel].label;
    selectAct = 0;
    const bool onPage = g_category >= 0 && std::strcmp(g_items[g_category].label, "Profiles") == 0, onTop = g_menuSel >= g_groupFirst;
    const int fromFolders = g_menuSel - g_groupFirst, folder = g_group - g_groupFirst;
    buildMenu();
    if (onTop) g_menuSel = g_groupFirst + fromFolders;
    if (g_group >= 0) g_group = g_groupFirst + folder;
    if (!onPage) return;
    int by = -1, same = -1;
    for (int i = g_category + 1; i < g_groupFirst; ++i) {
        if (by < 0 && act && g_items[i].action == act) by = i;
        if (g_items[i].kind == ItemKind::Run && was == g_items[i].label) same = i;
    }
    g_menuSel = act >= kUse && same >= 0 ? same : by >= 0 ? by : g_category + 2;
}

// A key while a name is typed.
void key(DWORD vk) {
    if (vk == VK_RETURN) { finishNaming(true); return; }
    if (vk == VK_ESCAPE) { finishNaming(false); return; }
    if (vk == VK_BACK) { if (namingFresh) typed.clear(); else if (!typed.empty()) typed.pop_back(); namingFresh = false; return; }
    BYTE state[256]{};
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) state[VK_SHIFT] = 0x80;
    if (GetKeyState(VK_CAPITAL) & 1) state[VK_CAPITAL] = 1;
    wchar_t ch[8]{};
    if (ToUnicode(vk, MapVirtualKeyW(vk, MAPVK_VK_TO_VSC), state, ch, 8, 4) != 1 || ch[0] < 32 || ch[0] > 126) return;
    if (namingFresh) { typed.clear(); namingFresh = false; }
    const std::string probe = "x" + std::string(1, static_cast<char>(ch[0])) + "x";
    if (wb::profile::cleanName(probe).size() != 3) return;       // not in a file name
    if (typed.size() < wb::profile::kNameMax) typed += static_cast<char>(ch[0]);
}
}  // namespace profiles
