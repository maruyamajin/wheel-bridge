// Recording views (RecordViews.h): a camera fixed in the car, on top of
// whatever view you drive in. Script thread. The camera is attached once and
// then left alone, so the picture never flickers; it is only placed again when
// you change something.
struct RecordCam {
    int cam = -1, view = 0;
    bool rendering = false, yielded = false;
    uint64_t since = 0, cutAt = 0;
    double blur = -1;
    wb::cam::Vec eye;
    wb::cam::RecordAdjust placed;
    // The adjustments shown in the menu are those of this view.
    int loaded = 0;
    wb::cam::RecordAdjust kept;
    uint64_t changedAt = 0;
    int presses = 0;
} g_record;
double g_recordView = 0;                 // the menu's number: 0 off, 1.. a view (not kept between games)
wb::cam::RecordAdjust g_recordAdjust;    // of the view shown
std::atomic<int> g_recordPresses{0};     // wheel thread: "Next recording view"

const wchar_t* recordKey(int view) {
    static const wchar_t* const k[wb::cam::kRecordCount] = {L"Passenger", L"Shoulder", L"Hands", L"Face", L"GearStick", L"Pedals", L"Rear", L"Dash"};
    return k[std::clamp(view, 1, wb::cam::kRecordCount) - 1];
}
void recordSave() {
    RecordCam& r = g_record;
    if (!r.loaded || g_recordAdjust == r.kept) return;
    const auto& a = r.kept = g_recordAdjust;
    iniWrite(L"RecordViews", recordKey(r.loaded), a.none() ? nullptr : fmt(L"%.0f %.0f %.0f %.0f %.0f %.0f", a.forward, a.up, a.side, a.turn, a.tilt, a.zoom).c_str(), iniFile().c_str());
}
void recordLoad(int view) {
    recordSave();
    wb::cam::RecordAdjust a;
    const std::wstring v = iniString(L"RecordViews", recordKey(view), L"");
    if (v.empty() || swscanf(v.c_str(), L"%lf %lf %lf %lf %lf %lf", &a.forward, &a.up, &a.side, &a.turn, &a.tilt, &a.zoom) != 6) a = {};
    a.forward = std::clamp(a.forward, -80.0, 80.0); a.up = std::clamp(a.up, -60.0, 60.0); a.side = std::clamp(a.side, -80.0, 80.0);
    a.turn = std::clamp(a.turn, -180.0, 180.0); a.tilt = std::clamp(a.tilt, -80.0, 80.0); a.zoom = std::clamp(a.zoom, -40.0, 40.0);
    g_recordAdjust = g_record.kept = a;
    g_record.loaded = view;
}
void recordHide(Natives& n) {
    RecordCam& r = g_record;
    if (r.cam >= 0) {
        if (r.rendering && n.has(kRenderScriptCams)) n.run(kRenderScriptCams, {0, 0, 0, 1, 0, 0});
        if (n.has(kDestroyCam)) n.run(kDestroyCam, {icell(r.cam), 0});
    }
    r.cam = -1; r.view = 0;
    r.rendering = r.yielded = false;
}
// The screen belongs to another camera of ours already: this one goes without a word.
void recordDrop(Natives& n) {
    RecordCam& r = g_record;
    if (r.cam >= 0 && n.has(kDestroyCam)) n.run(kDestroyCam, {icell(r.cam), 0});
    r.cam = -1; r.view = 0;
    r.rendering = r.yielded = false;
}
// Every tick in the driver's seat, before anything else decides on a view: the
// view wanted now, 0 for none.
int recordWanted() {
    RecordCam& r = g_record;
    const uint64_t now = GetTickCount64();
    const int presses = g_recordPresses.load();
    if (replay::active()) {                            // a replay chooses them itself
        if (presses != r.presses) { r.presses = presses; replay::nextInside(); }
        const int view = replay::inside();
        if (view && view != r.loaded) recordLoad(view);
        r.cutAt = now;
        return view;
    }
    if (presses != r.presses) {
        r.presses = presses;
        g_recordView = (static_cast<int>(g_recordView) + 1) % (wb::cam::kRecordCount + 1);
        r.cutAt = now;
        const int v = static_cast<int>(g_recordView);
        toast(v ? wb::cam::kRecordViews[v - 1].name : "Recording view off");
    }
    int view = std::clamp(static_cast<int>(std::lround(g_recordView)), 0, wb::cam::kRecordCount);
    if (!view) { if (r.loaded) { recordSave(); r.loaded = 0; g_recordAdjust = {}; } return 0; }
    // Cuts by themselves, for filming: not while the menu is open (you may be placing one).
    if (g_cfg.cam.recordCut > 0 && !g_menuOpen) {
        if (!r.cutAt) r.cutAt = now;
        if (now - r.cutAt >= g_cfg.cam.recordCut * 1000) { r.cutAt = now; view = view % wb::cam::kRecordCount + 1; g_recordView = view; }
    } else r.cutAt = now;
    if (view != r.loaded) recordLoad(view);
    else if (!(g_recordAdjust == r.kept)) {
        if (!r.changedAt) r.changedAt = now;
        if (now - r.changedAt > 2000) { recordSave(); r.changedAt = 0; }
    } else r.changedAt = 0;
    return view;
}
// Shows view `view`; `clear`: nothing else needs the screen (aiming, the phone, a cutscene).
void recordShow(Natives& n, const Entity& veh, const wb::cam::Vec& pos, const wb::cam::Vec& eyes, int view, bool clear) {
    RecordCam& r = g_record;
    const uint64_t now = GetTickCount64();
    auto flag = [&](uint64_t id, std::initializer_list<uint64_t> args) { if (!n.has(id)) return false; uint64_t* x = n.run(id, args); return x && (x[0] & 0xFF) != 0; };
    if (!clear) { if (r.cam >= 0) recordHide(n); return; }
    const auto shot = wb::cam::recordShot(view, eyes, g_recordAdjust);
    uint64_t a, b;
    if (r.cam < 0) {
        vcells(pos, a, b);
        static const uint32_t kScripted = joaat("DEFAULT_SCRIPTED_CAMERA");
        uint64_t* x = n.run(kCreateCamWithParams, {kScripted, a, b, 0, 0, fcell(shot.fov), 1, 2});
        const int cam = x ? static_cast<int>(static_cast<int32_t>(x[0] & 0xFFFFFFFF)) : -1;
        if (cam < 0 || (n.has(kDoesCamExist) && !flag(kDoesCamExist, {icell(cam)}))) return;
        r.cam = cam;
        r.view = 0; r.blur = -1;
        cockpitCamHints(n, cam);
        if (n.has(kSetCamNearClip)) n.run(kSetCamNearClip, {icell(cam), fcell(0.05)});
    }
    if (r.view != view || !(r.placed == g_recordAdjust) || wb::cam::length(r.eye - eyes) > 0.01) {
        vcells(shot.eye, a, b);
        n.run(kAttachCamToEntity, {icell(r.cam), veh.a, veh.b, a, b, 1});
        vcells(shot.target, a, b);
        n.run(kPointCamAtEntity, {icell(r.cam), veh.a, veh.b, a, b, 1});
        n.run(kSetCamFov, {icell(r.cam), fcell(shot.fov)});
        if (r.view != view) log(fmt(L"Recording view: %hs, camera at %.2f %.2f %.2f in the car, field of view %.0f.", wb::cam::kRecordViews[view - 1].name, shot.eye.x, shot.eye.y, shot.eye.z, shot.fov));
        r.view = view; r.placed = g_recordAdjust; r.eye = eyes;
    }
    if (r.blur != g_cfg.cam.motionBlur && n.has(kSetCamMotionBlur)) { r.blur = g_cfg.cam.motionBlur; n.run(kSetCamMotionBlur, {icell(r.cam), fcell(r.blur / 100.0)}); }
    if (!r.rendering) {
        if (n.has(kSetCamActive)) n.run(kSetCamActive, {icell(r.cam), 1});
        n.run(kRenderScriptCams, {1, 0, 0, 1, 0, 0});
        r.rendering = true; r.since = now;
    } else if (n.has(kIsCamRendering) && now - r.since > 1500 && !flag(kIsCamRendering, {icell(r.cam)})) {
        log(L"Recording view: another camera took the screen (a cutscene?); off.");
        g_recordView = 0;
        replay::noInside();
        recordHide(n);
    }
}
#include "TvCameras.inl"
bool recordHidesHud() { return g_cfg.cam.recordHideHud && (g_record.rendering || g_tv.rendering) && !g_menuOpen; }
