#pragma once
#include <algorithm>
#include <string>
#include <cstdint>

namespace wb::radio {
inline bool visible(bool enabled,bool driving,bool blocked,bool phone,bool on,bool tuning,uint32_t station) {
    return enabled && driving && !blocked && !phone && on && !tuning && station!=0;
}
inline std::string clean(std::string name) {
    for(char& c:name) if((unsigned char)c<32) c=' ';
    auto a=name.find_first_not_of(' ');
    if(a==std::string::npos) return {};
    name=name.substr(a,name.find_last_not_of(' ')-a+1);
    return name=="NULL"||name=="~NULL~"||name=="[NULL]"||name=="0"?"":name;
}
inline std::string cut(const std::string& s,size_t bytes) {
    if(bytes>=s.size()) return s;
    while(bytes && (s[bytes]&0xc0)==0x80) --bytes;
    return s.substr(0,bytes);
}
// Letters, numbers and simple punctuation only, under one fixed art directory.
inline std::string artFile(const std::string& title,const std::string& artist) {
    if(title.empty()) return {};
    std::string n=artist.empty()?title:artist+" - "+title;
    for(char& ch:n)
        if(std::string("<>:\"/\\|?*").find(ch)!=std::string::npos || (unsigned char)ch<32) ch='_';
    while(!n.empty() && (n.front()=='.'||n.front()==' ')) n.erase(0,1);
    return cut(n,130);
}
}
