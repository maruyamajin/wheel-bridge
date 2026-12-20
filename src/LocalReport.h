#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <cstdint>

namespace wb {
// Store-only ZIP. Snapshot only these three files, without absolute entry paths.
inline int localReport(const std::wstring& dir, const std::wstring& dest) {
    struct Entry { std::string name; uint32_t offset, crc, size; };
    std::vector<Entry> entries;
    std::vector<unsigned char> bytes;
    auto word=[&](uint32_t v){ bytes.push_back(v&255); bytes.push_back((v>>8)&255); };
    auto dword=[&](uint32_t v){word(v); word(v>>16);};
    auto header=[&](const Entry& e,bool central) {
        dword(central?0x02014b50:0x04034b50);
        if(central) word(20);
        word(20); word(0); word(0); word(0); word(33);
        dword(e.crc); dword(e.size); dword(e.size); word(e.name.size()); word(0);
        if(central){word(0);word(0);word(0);dword(0);dword(e.offset);}
        bytes.insert(bytes.end(),e.name.begin(),e.name.end());
    };
    constexpr DWORD cap=2*1024*1024;
    std::vector<unsigned char> data(cap);
    for (std::string name : {"WheelBridge.log","ViceHook.log","WheelBridge.ini"}) {
        const auto path=dir+std::wstring(name.begin(),name.end());
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(f==INVALID_HANDLE_VALUE) continue;
        LARGE_INTEGER len{}, tail{};
        BY_HANDLE_FILE_INFORMATION info{};

        tail.QuadPart=-static_cast<LONGLONG>(cap);
        if(!GetFileInformationByHandle(f,&info) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
           || !GetFileSizeEx(f,&len) || len.QuadPart<=0 ||
           (len.QuadPart>cap && (name=="WheelBridge.ini" || !SetFilePointerEx(f,tail,nullptr,FILE_END)))) {
            CloseHandle(f); continue;
        }
        data.resize(len.QuadPart>cap?cap:DWORD(len.QuadPart));
        DWORD got=0;
        bool ok=ReadFile(f,data.data(),DWORD(data.size()),&got,nullptr) && got==data.size();
        CloseHandle(f);
        if(!ok) continue;
        uint32_t crc=~0u;
        for(auto b:data){
            crc^=b;
            for(int i=0;i<8;++i) crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
        }
        entries.push_back({name,uint32_t(bytes.size()),~crc,got});
        header(entries.back(),false);
        bytes.insert(bytes.end(),data.begin(),data.end());
    }
    if(entries.empty()) return 0;
    uint32_t start=uint32_t(bytes.size());
    for(auto& e:entries) header(e,true);
    uint32_t size=uint32_t(bytes.size())-start;
    dword(0x06054b50);word(0);word(0);word(entries.size());word(entries.size());dword(size);dword(start);word(0);
    HANDLE out=CreateFileW(dest.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out==INVALID_HANDLE_VALUE) return 0;
    DWORD wrote=0;
    bool ok=WriteFile(out,bytes.data(),DWORD(bytes.size()),&wrote,nullptr) && wrote==bytes.size();
    CloseHandle(out);
    if(!ok) DeleteFileW(dest.c_str());
    return ok?int(entries.size()):0;
}
}
