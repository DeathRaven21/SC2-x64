#pragma once
#include "mainmenu_fixture.h"

namespace skirmishframe {
using mainmenu::U;
using mainmenu::Check;
constexpr const char* controls[]{"p1_ping","p2_ping","p1_mic","p2_mic","p1_micmuted","p2_micmuted","set4_check"};
enum { Count=7 };
inline U Bits(float value) { U out;std::memcpy(&out,&value,4);return out; }
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Multiplayer() const { return i%7!=1; }
    bool Controller() const { return i%5==2; }
    bool Options() const { return i&1; }
    bool Lost() const { return i&2; }
    bool Kicked() const { return i&4; }
    bool Launch() const { return i&8; }
    bool RefreshMap() const { return i&16; }
    bool RefreshSlots() const { return i&32; }
    bool Valid() const { return RefreshMap() || RefreshSlots() || i%3; }
    bool Active(U id) const { return Mix()&(id==17?1:2); }
    bool Visible(U j) const { return (Mix()>>(6+j))&1; }
    bool Voice(U id) const { return Mix()&(id==17?4:8); }
    bool Mute(U id) const { return Mix()&(id==17?16:32); }
    U Speaking() const { constexpr U ids[]{17,21,1,21};return ids[i/8%4]; }
    float Level(U j) const { return float((Mix()>>(14+j*3))&7)*.5f; }
    float Ping(U id) const {
        constexpr float values[]{-1,0,.125f,300.2f,399.75f,400,499.25f,500,520,0};
        return values[(i/64+(id==17?5:0))%10];
    }
    float Delta() const {
        constexpr float times[]{0,.5f,1,.51f,1.01f,.125f,-.125f,2.1f};
        return times[(Mix()>>20)&7];
    }
};
inline Trial trial{};
inline void Cancel() { std::printf(" cancel"); }
inline void Launch(bool force) { std::printf(" launch%d",int(force)); }
inline void MainMenu(bool active) { std::printf(" main%d",int(active)); }
inline std::string Localize(const char* table,const char* key) {
    return std::string(table?table:"-")+"."+key;
}
inline void Warning(const std::string& msg,const std::string& ok) {
    std::printf(" warning(%s,%s)",msg.c_str(),ok.c_str());
}
inline void RefreshPlayers() { std::printf(" players"); }
inline void SyncMap() { std::printf(" map"); }
inline void DisplayOptions(U count) { std::printf(" options%u",count); }
inline bool HasVoice(U id) { std::printf(" has%u",id);return trial.Voice(id); }
inline bool Muted(U id) { std::printf(" mute%u",id);return trial.Mute(id); }
inline float Ping(U id) { std::printf(" ping%u",id);return trial.Ping(id); }
inline void Texture(const char* path) {
    auto* name=std::strrchr(path,'/');
    Check(name && std::string(path,name-path)=="/textures/ui/common/pc/frontend/common");
    std::printf(" %s",name+1);
}
inline void Refresh(const char* name) { std::printf(" refresh(%s)",name); }
inline void State(bool lost,bool kicked,bool launch,bool map,bool slots,U voice,U ping,U visible) {
    std::printf(" [%d%d%d%d%d %08x %08x %02x]",int(lost),int(kicked),int(launch),int(map),
                int(slots),voice,ping,visible);
}
inline void Label(const std::string& text,U color) { std::printf(" %s/%08x",text.c_str(),color); }
inline void Level(int key,U value) { std::printf(" %d/%08x",key,value); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Speaking();
        engine.Dump();
        for (float dt:{trial.Delta(),.5f,1.0f,.25f,2.0f}) {
            engine.Frame(dt);
            engine.Dump();
        }
        engine.Leave();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishframe
