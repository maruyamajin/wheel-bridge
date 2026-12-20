#include "SuspensionResearch.h"
#include <algorithm>
#include <cassert>
#include <limits>
using namespace wb::susp;
struct Fixture {
    uint64_t owner=0x20000, gb=0x60000, wheels[4]={0x30000,0x31000,0x32000,0x33000};
    int listReads=0;
    bool swap=false, missingBlock=false;
    float depth=.14f;
    static bool read(uint64_t at,void* out,size_t n,void* ctx) {
        auto& f=*static_cast<Fixture*>(ctx);
        if(at==f.owner+0x2a8 && n==8){std::memcpy(out,&f.gb,n);return true;}
        if(at==f.owner-0x2b38 && n==32){
            std::memcpy(out,f.wheels,n);
            if(++f.listReads==2 && f.swap)std::memset(out,0,n);
            return true;
        }
        for(int i=0;i<4;i++)if(at==f.wheels[i]+0x80 && n==0xc0 && !f.missingBlock){
            auto* b=static_cast<unsigned char*>(out);
            float d=f.depth+i*.01f;
            uint16_t mat=421+i;
            std::memcpy(b+4,&d,4);std::memcpy(b+0xa8,&mat,2);
            b[0x20]=1;b[0xbc]=i%2;
            return true;
        }
        return false;
    }
    Frame get(){listReads=0;return sample({read,this},owner,gb,0x2a8);}
};
int main(){
    Fixture f;
    auto a=f.get();
    assert(a.status==sampled && std::abs(a.wheels[3].depth-.17f)<1e-6);
    assert(a.wheels[3].material==424 && a.wheels[1].offroad==1 && a.wheels[2].hit==1);
    assert(sample({Fixture::read,&f},f.owner,0x70000,0x2a8).status==unverified);
    assert(sample({Fixture::read,&f},f.owner,f.gb,0x290).status==unverified);
    f.swap=true;assert(f.get().status==changed);f.swap=false;
    f.missingBlock=true;assert(f.get().status==missing);f.missingBlock=false;
    f.depth=std::numeric_limits<float>::quiet_NaN();assert(f.get().status==invalid);
    f.depth=0;assert(f.get().status==sampled);
    f.wheels[1]=f.wheels[0];assert(f.get().status==invalid);
    std::string names,values,bad;
    header(names);append(values,a);append(bad,f.get());
    for(auto* s:{&names,&values,&bad})assert(std::count(s->begin(),s->end(),',')==17);
    assert(bad.find(",2,")==std::string::npos && bad.find(",3,-1,-1,-1,-1")==0);
    std::puts("Suspension fixtures passed");
    std::puts(names.c_str());std::puts(values.c_str());std::puts(bad.c_str());
}
