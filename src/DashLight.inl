// Run on the low-frequency overlay worker, never on the force or render path.
std::atomic<bool> g_sampleLight{false};
std::atomic<int> g_sceneLight{-1};
// Research (Brightness test): the middle of 12 spots over the road and sky, 0..255.
std::atomic<bool> g_lightWanted{false};
std::atomic<int> g_lightAll{-1};
HWND foregroundGame() {
    HWND w=GetForegroundWindow();
    DWORD pid=0;
    RECT r{};
    if(!w || !GetWindowThreadProcessId(w,&pid) || pid!=GetCurrentProcessId() ||
       IsIconic(w) || GetWindow(w,GW_OWNER) || !GetClientRect(w,&r) ||
       r.right<480 || r.bottom<270) return nullptr;
    return w;
}
void sampleLight(uint64_t age) {
    static wb::dash::Light light;
    static uint64_t next=0;
    static HWND last=nullptr;
    const auto now=GetTickCount64();
    if(now<next) return;
    next=now+150;
    if(g_lightWanted.load() && age<300) {
        int v[12], n=0; RECT q{};
        if(HWND g=foregroundGame()) if(GetClientRect(g,&q)) if(HDC dc=GetDC(g)) {
            for(int i=0;i<12;++i) {
                const COLORREF p=GetPixel(dc,q.right*(44+4*(i%6))/100,q.bottom*(i<6?40:45)/100);
                if(p!=CLR_INVALID) v[n++]=(54*GetRValue(p)+183*GetGValue(p)+19*GetBValue(p))/256;
            }
            ReleaseDC(g,dc);
        }
        for(int i=1;i<n;++i) for(int j=i;j>0 && v[j]<v[j-1];--j) std::swap(v[j],v[j-1]);
        g_lightAll=n>=8 && v[n-1]>0 ? v[n/2] : -1;
    }
    HWND w=age<300 && g_sampleLight.load() ? foregroundGame() : nullptr;
    if(w!=last || !w) { light.reset(); last=w; g_sceneLight=-1; }
    if(!w) return;
    RECT r{};
    constexpr int xy[5][2]={{48,42},{64,39},{55,49},{73,46},{42,36}};
    COLORREF rgb=CLR_INVALID;
    if(GetClientRect(w,&r)) {
        const auto& pos=xy[light.index];
        if(HDC dc=GetDC(w)) {
            rgb=GetPixel(dc,r.right*pos[0]/100,r.bottom*pos[1]/100);
            ReleaseDC(w,dc);
        }
    }
    if(rgb==CLR_INVALID || GetForegroundWindow()!=w) {
        light.reset(); g_sceneLight=-1; return;
    }
    const double l=light.push((54*GetRValue(rgb)+183*GetGValue(rgb)+19*GetBValue(rgb))/256);
    const bool valid=light.n==5 && *std::max_element(light.samples,light.samples+5)>0;
    g_sceneLight=valid?int(std::lround(100*l)):-1;
}
