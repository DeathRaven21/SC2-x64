#pragma once
#include "sound_trace.h"

namespace soundtest {
struct Point { float x,y,z; };
inline bool profile=false;
inline U randomValue=0;
inline int Chance() { std::printf(" ?%u",randomValue); return int(randomValue); }
inline int GetStatus(const char* path,U flags,int& index) {
    std::printf(" {%s:%u}",path,flags);
    index=unsigned(*path)%6;
    switch (attempt%13) {
    case 2:return 0x25;
    case 3:return 0x54;
    case 4:return 0x43;
    default:return 0;
    }
}
struct Data {
    unsigned state=0;
    int id=0;
    Point point{};
    U callbackId=0;
    const char* Name() const {
        return id%2 ? "test sound with a long name" : "beep";
    }
    bool Property(const char* key,void* out) {
        std::printf(" %d.%s",id,key);
        if (!std::strcmp(key,"LOD")) {
            if (attempt%7==0) return false;
            *static_cast<int*>(out)=2+id%4;
        } else if (!std::strcmp(key,"PlayChance")) {
            if (attempt%5==0) return false;
            *static_cast<int*>(out)=20*(id+1);
        } else if (!std::strcmp(key,"Duck")) {
            if (id%3==2) return false;
            *static_cast<float*>(out)=id==3 ? 2.f : -6.f*float(1+id);
        } else if (!std::strcmp(key,"test sound property")) {
            *static_cast<float*>(out)=float(id)+0.25f;
        } else return false;
        return true;
    }
    bool Priority(float& out) {
        std::printf(" %d.priority",id);
        if (id==3) return false;
        out=float(id);
        return true;
    }
    const char* NameProperty() { std::printf(" %d.name",id); return Name(); }
    int CategoryIndex() { std::printf(" %d.cat",id); return id%3==2 ? 1 : 2; }
    void SetCallbackId(unsigned v) { callbackId=v; std::printf(" %d.cb%u",id,v); }
    void Play() { std::printf(" %d.play",id); state|=16; }
    void Halt(bool immediate) { std::printf(" %d.stop%d",id,immediate); state&=~16u; }
    int Find(const char* key) {
        std::printf(" %d@%s",id,key);
        return key[0]=='?' ? -1 : key[0]%3;
    }
    int Find(int n) { std::printf(" %d#%d",id,n); return n==1 ? -1 : n; }
};
inline int Channels() { std::printf(" channels"); return 11+int(attempt%23); }
inline void Frame() { std::printf(" update"); }
inline void Profile() { std::printf(" profile"); }
inline void Label(const Point& p,const char* text,int a,int b) {
    std::printf(" [%08x:%s:%d:%d]",Hash(&p,sizeof p),text,a,b);
}
} // namespace soundtest
