// Read-only radio overlay. ViceHook 0.27.1 keeps the last station even
// after power-off, so never infer power from the selected station alone.
namespace radiohud {
using namespace wb::radio;
struct Api {
    HMODULE vh=GetModuleHandleW(L"ViceHook.dll");
    uint32_t (*version)()=proc<uint32_t(*)()>(vh,"getGameVersion");
    void* (*image)(size_t*)=proc<void*(*)(size_t*)>(vh,"getGameImage");
    BOOL (*read)(const void*,void*,size_t)=proc<BOOL(*)(const void*,void*,size_t)>(vh,"memRead");
    uint32_t (*station)()=proc<uint32_t(*)()>(vh,"radioStationNow");
    int (*label)(uint32_t,char*,int)=proc<int(*)(uint32_t,char*,int)>(vh,"textLabelGet");
    float (*width)(const char*,float)=proc<float(*)(const char*,float)>(vh,"getTextWidth");
    void (*release)(int)=proc<void(*)(int)>(vh,"releaseTexture");
    using Emitter=uint8_t*(*)(uint8_t*);
    Emitter emitter=nullptr;
    const uint8_t* managerSlot=nullptr;
    bool ready() {
        if(!version||!image||!read||!station||!label||version()!=1794606036u) return false;
        size_t size=0;
        auto base=static_cast<uint8_t*>(image(&size));
        if(!base||size<0xAB5CDF8+sizeof(void*)) return false;
        // Match this build's emitter accessor before using it. Same read path
        // as ViceHook's radio.cpp. Unsupported layouts leave the HUD hidden.
        constexpr uint8_t expected[]={0x56,0x48,0x83,0xEC,0x20,0x48,0x89,0xCE,0x8B,0x89,0xA0,0x0F,0,0};
        uint8_t bytes[sizeof expected]{};
        if(!read(base+0x4FD4560,bytes,sizeof bytes)||std::memcmp(bytes,expected,sizeof bytes)) return false;
        managerSlot=base+0xAB5CDF8;
        emitter=reinterpret_cast<Emitter>(base+0x4FD4560);
        return true;
    }
    bool powered() const {
        uint8_t* m=nullptr;
        uint32_t state=0;
        if(!read(managerSlot,&m,sizeof m)||!m||!read(m+0xfa0,&state,4)) return false;
        auto e=emitter(m);
        return e && read(e+0x200,&state,4) && state==1;
    }
    std::string lookup(uint32_t key) const {
        char buf[512]{};
        if(!key || key==UINT32_MAX) return {};
        int len=label(key,buf,sizeof buf);
        if(len<=0 || len>=int(sizeof buf)) return {};
        buf[sizeof buf-1]=0;
        return clean(buf);
    }
    std::string fit(const std::string& text,float height,float maxW) const {
        if(!width) return cut(text,30);
        if(width(text.c_str(),height)<=maxW) return text;
        size_t lo=0,hi=text.size();
        while(lo+1<hi) {
            size_t mid=(lo+hi)/2;
            if(width((cut(text,mid)+"...").c_str(),height)<=maxW) lo=mid;
            else hi=mid;
        }
        return cut(text,lo)+"...";
    }
};
struct Card {
    Entity vehicle{};
    uint32_t station=0;
    int texture=-1;
    uint64_t retryAt=0;
    int requests=0;
    uint64_t next=0,nextSong=0,nextArt=0;
    std::string title,artist,name,line1,line2,line3;
    float aspect=0,lastScale=0;
    void clearArt(Api& api) {
        if(texture>=0 && api.release) api.release(texture);
        texture=-1;
        retryAt=0;
        requests=0;
        nextArt=0;
    }
    void hide(Api& api) {
        if(station) clearArt(api);
        station=0;
        nextSong=0;
        title.clear();artist.clear();name.clear();
        aspect=0;
    }
    void art(Api& api,uint64_t now) {
        if(texture>=0 || !api.release || !g_hudApi.ok || title.empty() || now<nextArt) return;
        nextArt=now+5000;
        const auto file=artFile(title,artist);
        if(file.empty()) return;
        wchar_t leaf[180]{};
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,file.c_str(),-1,leaf,180)) return;
        auto folder=g_dir+L"WheelBridge\\covers";
        const auto stem=folder+L"\\"+leaf;
        for(auto ext:{L".jpg",L".png",L".jpeg"}) {
            auto path=stem+ext;
            WIN32_FILE_ATTRIBUTE_DATA data{};
            if(!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&data) ||
               (data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) ||
               data.nFileSizeHigh || data.nFileSizeLow>4*1024*1024) continue;
            texture=g_hudApi.create(utf8(path).c_str());
            if(texture>=0) break;
        }
        if(texture<0 && requests<2 && now>=retryAt && g_cfg.hud.onlineCovers && !artist.empty()){
            CreateDirectoryW(folder.c_str(),nullptr);
            if(covers::queue(title,artist,stem)) {
                ++requests;
                retryAt=now+60000;
                nextArt=now+1800;
            }
        }
    }
    void tick(Natives& n,Entity veh,bool driving,Api& api,bool supported) {
        if(!g_ui.ok || !g_cfg.hud.radio || !driving || !veh.valid() || g_hudBlocked.load() || g_phoneUp.load()) {
            if(station) hide(api);
            next=0;
            return;
        }
        static bool logged=false;
        if(!logged) {
            log(supported?L"Radio HUD: power reader ready.":L"Radio HUD: unsupported build or missing ViceHook API, hidden.");
            logged=true;
        }
        if(!supported) return;
        auto now=GetTickCount64();
        if(!(vehicle==veh)){hide(api);vehicle=veh;next=0;}
        if(now>=next) {
            next=now+100;
            const bool on=api.powered();
            if(!on) { hide(api);return; }
            constexpr uint64_t tuning=0xB5DEB19A5EAE58C6ull;
            auto ret=n.has(tuning)?n.run(tuning,{}):nullptr;
            const bool changing=ret && (ret[0]&0xff);
            const uint32_t key=api.station();
            if(!visible(g_cfg.hud.radio,driving,g_hudBlocked.load(),g_phoneUp.load(),on,changing,key)) {hide(api);return;}
            if(key!=station) {hide(api);station=key;}
            if(now>=nextSong) {
                nextSong=now+750;
                const auto titleNow=api.lookup(uint32_t(n.intOf(0x2698153DBC2B0B9Aull,veh)));
                const auto artistNow=api.lookup(uint32_t(n.intOf(0x4561E0BA4D1CE9CAull,veh)));
                auto stationNow=api.lookup(key);
                if(stationNow.empty()){
                    constexpr uint64_t idx=0x3F95236C1750883Bull, label=0xFB9357464D7135EAull;
                    auto r=n.has(idx)?n.run(idx,{}):nullptr;
                    if(r && uint32_t(*r)<256 && n.has(label)){
                        auto v=n.run(label,{uint32_t(*r)});
                        if(v) stationNow=api.lookup(uint32_t(*v));
                    }
                }
                if(stationNow.empty()) stationNow="RADIO";
                if(title!=titleNow||artist!=artistNow||name!=stationNow){
                    clearArt(api);
                    title=titleNow;artist=artistNow;name=stationNow;aspect=0;
                    log(fmt(L"Radio HUD: station %08X, title %d, artist %d.",key,!title.empty(),!artist.empty()));
                }
            }
        }
        if(!station || name.empty() || g_menuOpen) return;
        art(api,now);
        draw(api);
    }
    void draw(Api& api) {
        const float a=std::clamp(windowAspect(),1.f,4.f);
        const auto& hud=g_cfg.hud;
        auto place=g_edit.active?g_edit.p[2]:wb::layout::Place{hud.radioRight,hud.radioTop,hud.radioSize};
        wb::layout::fit(2,place,.419/.096/a);
        auto bounds=wb::layout::box(2,place,.419/.096/a);
        const float w=bounds.w,h=bounds.h,x=bounds.x,y=bounds.y,scale=h/.096f;
        const float size=.076f*scale/a, ax=x+.011f*scale/a,ay=y+.010f*scale,tx=x+.100f*scale/a;
        if(aspect!=a || lastScale!=scale) {
            aspect=a;lastScale=scale;
            line1=api.fit(title.empty()?"ON AIR":name,.014f*scale,.30f*scale/a);
            line2=api.fit(title.empty()?name:title,.023f*scale,.30f*scale/a);
            line3=api.fit(artist.empty()?(title.empty()?"LIVE RADIO":"NOW PLAYING"):artist,.017f*scale,.30f*scale/a);
        }
        g_ui.rect(x,y,w,h,0x0D1220E8);
        g_ui.rect(x,y,.003f*scale/a,h,0x32E1C8FF);
        if(texture>=0) g_hudApi.image(texture,ax,ay,size,.076f*scale,1.f);
        else {
            g_ui.rect(ax,ay,size,.076f*scale,0x19363FFF);
            const float bars[]={.016f*scale,.032f*scale,.045f*scale,.024f*scale,.036f*scale};
            for(int i=0;i<5;i++)
                g_ui.rect(ax+(.015f*scale+.010f*scale*i)/a,ay+.038f*scale-bars[i]/2,.005f*scale/a,bars[i],0x40E0C5FF);
        }
        g_ui.text(line1.c_str(),tx,y+.009f*scale,.014f*scale,0x5EEAD4FF,0);
        g_ui.text(line2.c_str(),tx,y+.033f*scale,.023f*scale,0xFFFFFFFF,0);
        g_ui.text(line3.c_str(),tx,y+.066f*scale,.017f*scale,0xCED6E7FF,0);
    }
};
}
