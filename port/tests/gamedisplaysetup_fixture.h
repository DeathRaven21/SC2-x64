#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>

namespace displaysetup {
using U=std::uint32_t;
inline U trial,attempt;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"setup %u line %d\n",trial,line);std::abort(); }
}
inline U Vertex() {
    constexpr U v[]={4,3,4,5,6,4,4,~0u,4,4,4,5,4};
    return v[trial%13];
}
inline U Pixel() {
    constexpr U p[]={8,8,7,8,9,~0u,8,9,8,9,10};
    return p[trial%11];
}
inline bool Allow() { return trial%5!=0; }
inline bool Stored() { return (trial/11)%3!=0; }
inline int Pref(const char* name,int fallback) {
    if (!Stored()) return fallback;
    if (!std::strcmp(name,"Windows.Main.x")) return int(trial%6)*1170-2400;
    if (!std::strcmp(name,"Windows.Main.y")) return int(trial%9)*257-1250;
    if (!std::strcmp(name,"Windows.Main.width")) return 900+int(trial%1152);
    Check(!std::strcmp(name,"Windows.Main.height"));
    return 500+int(trial%645);
}
inline int Integer(const char* name) {
    std::printf(" I%s",name);
    if (!std::strcmp(name,"vsync")) return int((trial/51)%3);
    Check(!std::strcmp(name,"antialiasing"));
    constexpr int aa[]={0,1,31,32,33,138,129,74,-1,-33,0x1ff};
    // Reopen the player profile with 2x AA and VSync off on two different devices.
    return trial==7 || trial==8 ? 64 : aa[trial%11];
}
inline const char* Text(const char* name) {
    std::printf(" T%s",name);
    constexpr const char* primary[]{"windowed","1440,900,59","windowed","800,0,75","",
                                    "WINDOWED","2560,1440,120","1080x1200","2048,1024,0","1024,768,85"};
    constexpr const char* secondary[]{"disabled","1600,900,75","disabled","640,480,0","INVALID","disabled",""};
    if (!std::strcmp(name,"primary_adapter"))
        return trial==7 || trial==8 ? "1024,768,100" : primary[(trial/9)%10];
    Check(!std::strcmp(name,"secondary_adapter"));
    return secondary[(trial/73)%7];
}
struct Bounds { int left,top,right,bottom; };
inline Bounds Monitor(int x,int y) {
    std::printf(" M(%d,%d)",x,y);
    return x<0?Bounds{-1280,-300,0,720}:Bounds{0,0,1920,1080};
}
template<class Context>
bool Create(const char* name,bool maximize,int x,int y,const Context& mode,bool configuring) {
    Check(!std::strcmp(name,"Supreme Commander 2") && !maximize && configuring);
    std::printf(" C(%d,%d) %u.%u.%d.%d",x,y,U(mode.api),mode.adapter,int(mode.vsync),int(mode.option08));
    for (auto& head:mode.heads)
        std::printf(" [%d:%u,%u,%u:%u.%u]",int(head.fullscreen),head.mode.width,head.mode.height,
                    head.mode.refresh,head.sampleType,head.sampleQuality);
    return ++attempt>(trial/23)%3;
}
inline void Active() { std::printf(" Active"); }
inline void Register(bool windowed) { std::printf(" Options%d",int(windowed)); }
inline void Movie() { std::printf(" Movie"); }
inline void Result(bool ok,bool configuring,bool allow,bool cursor) {
    std::printf(" %d%d%d%d\n",int(ok),int(configuring),int(allow),int(cursor));
}
template<class T> int Run(int argc,char** argv) {
    T target;
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        attempt=0;
        std::printf("%u",trial);
        std::vector<const char*> args{"game"};
        if (trial&64) args.push_back("/d3d10");
        if (trial&128) args.push_back("-maximized");
        if (trial&256) args.insert(args.end(),{"/position",trial&16?"1234567":"-11111",trial&32?"125":"-5000"});
        if (trial&512) args.insert(args.end(),{"+adapter",trial&8?"2":"-1"});
        switch (trial%9) {
        case 0: args.insert(args.end(),{"/size","1700","748","-safe"});break;
        case 1: args.insert(args.end(),{"/windowed","760","620"});break;
        case 2: args.insert(args.end(),{"/fullscreen","1900","720"});break;
        case 3: args.insert(args.end(),{"/dualhead","900","1000","1728","768"});break;
        case 4: args.insert(args.end(),{"/fullscreen","1600","1024","/multimon","1600","1000"});break;
        case 5: args.insert(args.end(),{"/fullscreen","0","720","+size","1920","1080"});break;
        case 6: args.insert(args.end(),{"/dualhead","0","720"});break;
        }
        target.Init(int(args.size()),args.data());
    }
    return 0;
}
} // namespace displaysetup
