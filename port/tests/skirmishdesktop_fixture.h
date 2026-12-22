#pragma once
#include "skirmishroster_fixture.h"

namespace skirmishdesktop {
using skirmishroster::U;
using skirmishroster::Check;
using skirmishroster::script;
using skirmishroster::Localize;
enum Id { Name,Team,Faction,Color,Avatar,Ready,Host,Mic,MicMuted,MicOn,PingLabel,TeamPress,
          ColorPress,FactionPress,TeamBG,ColorBG,FactionBG,Group,Empty,NameDown,TeamDown,
          ColorDown,FactionDown,NameUp,TeamUp,ColorUp,FactionUp,Image,Background,MapTeam,
          Stride,TitlePing=8*Stride,TitleReady,Count };
inline std::string NameOf(U id) {
    const auto number=std::to_string(id/Stride+1);
    if (id==TitlePing) return "label_title_ping";
    if (id==TitleReady) return "label_title_ready";
    switch (id%Stride) {
    case Group:return "g_player"+number;
    case Image:return "topdown"+number+"_img";
    case Background:return "topdown"+number+"_posbg";
    case MapTeam:return "topdown_team"+number;
    }
    constexpr const char* fields[]{"name","team","faction","color","avatar","ready","host","mic",
        "micmuted","micon","ping","team_bg_p","color_bg_p","faction_bg_p","team_bg","color_bg",
        "faction_bg","","empty","name_downarrow","team_downarrow","color_downarrow","faction_downarrow",
        "name_uparrow","team_uparrow","color_uparrow","faction_uparrow"};
    return "p"+number+"_"+fields[id%Stride];
}
struct Trial:skirmishroster::Trial {
    unsigned Positions() const { return 2+(Mix()>>16)%7; }
    unsigned MapSize() const { return Positions()-(Mix()>>6)%3; }
    unsigned Capacity() const { return (Mix()>>4)%9; }
    U Selected() const { return 19+(Mix()>>7)%10; }
    U HostId() const { return 19+(Mix()>>9)%8; }
    U Start(U seat) const { return ((Mix()>>21)+seat*((Mix()>>9)%4))%Positions(); }
    const char* Spawn() const { return (Mix()>>30)==0?"rANdOmized":"fixed"; }
    bool Ready(U seat) const { return (Mix()>>(16+seat))&1; }
    bool Enabled(U id) const { return (Mix()>>(id%26+2))&1; }
    long long Account(U seat) const { return (static_cast<long long>(Mix())<<24)+seat; }
};
inline Trial trial{};
inline U Bits(float value) { U bits;std::memcpy(&bits,&value,4);return bits; }
inline float Ping(U id) {
    constexpr float values[]{-1.f,0.f,30.125f,255.6f,999.75f};
    return values[((trial.Mix()>>10)+id)%5];
}
inline void Refresh(U id,bool enabled) { std::printf(" R%u.%d",id,enabled); }
inline void ReadyEvent(U id) { std::printf(" T%u",id); }
inline bool AvatarRequest(long long id) {
    std::printf(" A%lld",id);
    return ((id^trial.Mix())&1)!=0;
}
inline void Highlight(U id) { std::printf(" H%u",id); }
inline void Status(U j,const std::string& text,const std::string& texture,U color,bool ready) {
    if (j%Stride==Name) std::printf(" %x",color);
    if (text!="old") std::printf(" %u[%s]",j,text.c_str());
    if (!texture.empty()) std::printf(" %u{%s}",j,texture.c_str());
    if (ready) std::printf(" C%u",j);
}
inline void Values(const U* visible,const U* enabled,U voice) {
    for (U j=0;j<8;++j) std::printf(" %x/%x",visible[j],enabled[j]);
    std::printf(" %x",voice);
}
inline void Entry(bool level,U index,U value) { std::printf(" %c%u.%x",level?'L':'S',index,value); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial.i=i;
        std::printf("%u",i);
        T engine;
        engine.Display();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishdesktop
