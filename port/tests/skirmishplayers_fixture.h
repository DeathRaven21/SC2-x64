#pragma once
#include "mainmenu_fixture.h"

namespace skirmishplayers {
using mainmenu::U;
using mainmenu::Check;
enum Action { Flag,Mute,Voice,Ping,Ready,Observe,Avatar };
enum Item { Mic,First,Second,Third,Fourth,Unknown,Count };
constexpr const char* names[]{"i_voicechat","p1_micmuted","p2_micmuted","p3_micmuted",
                               "p4_micmuted","p5_micmuted"};
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Host() const { return i&1; }
    bool Controller() const { return i&2; }
    bool Multiplayer() const { return i&4; }
    bool Checked() const { return i&8; }
    bool Observer() const { return i&16; }
    bool VoiceOn() const { return i&32; }
    bool Overlay() const { return i&64; }
    U Seat(U row) const { return (row+(i>>7))%4; }
    U Capacity() const { return (Mix()>>17)%11; }
    U Selected() const { return 57+(Mix()>>14)%5; }
    bool Human(U j) const { return !j || ((Mix()>>(11+j))&1); }
    bool IsReady(U j) const { return (Mix()>>(5+j))&1; }
    U Position(U j) const { return (Mix()>>(18+j))%9; }
    long long Id(U j) const { return 0x130000002LL+12*i+j; }
    bool Visible(U j) const { return (Mix()>>(26+j))&1; }
    int Index() const { return int((Mix()>>13)%5); }
    int FlagIndex() const { return i%19?Index():258; }
};
inline Trial trial{};
inline std::string Loc(const char* table,const char* key) {
    std::printf(" {%s,%s}",table?table:"-",key);
    return std::string("loc/")+key;
}
inline void Submit(U player,U seat,U pos,bool ready) {
    std::printf(" submit/%u/%u/%u/%d",player,seat,pos,int(ready));
}
inline void Read(bool found,U player,U seat,U pos) {
    std::printf(" read/%d/%u/%u/%u",int(found),player,seat,pos);
}
inline void Muted(U player,bool value) { std::printf(" mute/%u/%d",player,int(value)); }
inline void Recording(bool value) { std::printf(" voice%d",int(value)); }
inline void Starts(U id) { std::printf(" starts%u",id); }
inline void ObserveRequest() { std::printf(" observe"); }
inline void Profile(long long id) { std::printf(" profile%lld",id); }
inline void TestPing() { std::printf(" ping"); }
inline void Texture(const char* path) {
    const char* name=std::strrchr(path,'/');
    Check(name && std::string("/textures/ui/common/pc/frontend/common")+name==path);
    std::printf(" %s",name+1);
}
inline void Refresh(const char* name) { std::printf(" refresh/%s",name); }
inline void State(U id,bool voice,U visible,U size) {
    std::printf(" |%u/%d/%u/%u",id,int(voice),visible,size);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.ReadSeat(trial.Index());
        auto label=engine.Name(static_cast<unsigned char>(i));
        std::printf(" %s",label.c_str());
        engine.Step(trial.Index(),true);
        engine.Step(trial.Index(),false);
        for (auto a:{Flag,Mute,Voice,Ping,Ready,Observe,Avatar}) engine.Act(a,0,2);
        engine.Act(Flag,trial.FlagIndex(),1);
        engine.Act(Ready,trial.Index(),1);
        engine.Act(Mute,trial.Index()+1,1);
        engine.Act(Voice,0,1);
        engine.Act(Ping,0,1);
        engine.Act(Observe,0,1);
        engine.Dump();
        engine.Act(Avatar,trial.Index(),1);
        engine.Act(Flag,int(i%8),1);
        engine.Act(Mute,trial.Index()+1,1);
        engine.Act(Voice,0,1);
        engine.Dump();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishplayers
