#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace userspawn {
using U=std::uint32_t;
constexpr U width=64,height=32;
constexpr const char* names[]={"CreateUnit","LotsOfProps","CreateProp"};
constexpr char setup[]="function LOC(x) return 'ui '..x end";
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Message(const char* line) { std::printf(" {%s}",line); }
inline void Packet(const char* bytes,U n) {
    std::printf(" /");
    for (U i=0;i<n;++i) std::printf("%02x",unsigned(static_cast<unsigned char>(bytes[i])));
}
inline bool Lookup(const char* id) {
    std::printf(" ?%s",id);
    return std::strcmp(id,"missing")!=0;
}
inline void Pick(float* out,float x,float y) {
    std::printf(" @%d,%d",int(x),int(y));
    out[0]=x*.125f+12.f;
    out[1]=34;
    out[2]=y*.125f-1.f;
}
inline void Fill(std::uint16_t* data) {
    for (U i=0;i<(width+1)*(height+1);++i)
        data[i]=std::uint16_t((i*1597+1849)%4096);
}
template<class Runner> int Run(int count) {
    Runner h;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        h.Begin(i%17!=0,i%5==1?~0u:U(i%3),i%2!=0,1+i%5,1+(i/5)%4,
                float((i*41)%573-18)*.125f,float(i%47-18)*.25f,float((i*61)%298-18)*.125f);
        h.Execute(i%3 ? "createprop /Props/TEST/MyPROP" : "CreateProp");
        h.Execute(i%6 ? "CreateUnit MiXeD" : "CreateUnit");
        h.Execute(i%3 ? "CreateUnit Missing 0" : "CreateUnit Passed 2");
        h.Execute(i%5 ? "CreateUnit abcdefghijklmnopqrstuvwxyz 1" : "CreateUnit unit -1");
        h.Execute(i%5 ? "CreateUnit unit 4" : "CreateUnit unit nonsense");
        char cmd[128];
        std::snprintf(cmd,sizeof cmd,"CreateUnit test 2 %d %d",i%6?i%269:0,i%6?i%87:0);
        h.Execute(cmd);
        h.Execute(cmd);
        h.Execute("CreateProp A");
        if (i%47==1) h.Execute("LotsOfProps");
        else if (i%47==2) h.Execute("LotsOfProps UPPER");
        else {
            std::snprintf(cmd,sizeof cmd,"LotsOfProps /Props/TEST/BuILdING %d",i%12-3);
            h.Execute(cmd);
        }
        std::printf(" %08x\n",h.Next());
    }
    return 0;
}
} // namespace userspawn
