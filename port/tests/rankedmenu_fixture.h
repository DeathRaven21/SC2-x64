#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace rankedmenu {
using mainmenu::Check;
using mainmenu::U;
using mainmenu::Service;
enum Item {
    Find,Back,Modes,Factions,Tabs,CancelFind,Search,Options,Message,Ranked,Assassination,
    Supremacy,RankedText,UnrankedText,ChallengeGroup,Challenge,Mark,Range,Player,Avatar,
    Rating,Low,High,UEF,Cybran,Illuminate,Random,Unranked,Source,Count
};
constexpr const char* names[]{
    "b_find","b_cancel","rg_mode","rg_faction","rg_tabs","b_cancel_find","searching_dialog",
    "g_options","match_message","tab_ranked","rb_mode_asn","rb_mode_sup","label_ranked",
    "label_unranked","g_challenge_toggle","challenge_checkbox","challenge_check","g_rating_range",
    "player_name_label","player_avatar","player_rating","min_rating_val","max_rating_val",
    "uef","cyb","ill","rnd","unranked","source"
};
constexpr Item parents[]{
    Count,Count,Options,Options,Options,Search,Count,Count,Search,Tabs,Modes,Modes,Options,
    Options,Options,ChallengeGroup,ChallengeGroup,Search,Search,Search,Search,Range,Range,
    Factions,Factions,Factions,Factions,Tabs,Count
};
constexpr Item labels[]{Message,Player,Rating,Low,High};
constexpr U actions=14;
struct Trial {
    U i;
    bool Controller() const { return i%71==1; }
    bool Active() const { return i&2; }
    bool Visible() const { return i&4; }
    bool Ready() const { return i%11!=7; }
    bool DLC() const { return i&16; }
    bool Accepted() const { return i%7!=4; }
    bool Prefs() const { return i%5!=4; }
    bool Session() const { return i&64; }
    bool AvatarReady() const { return i&8; }
    bool Matched() const { return Session() && i%5==1; }
    bool Radio(U j) const { return parents[j]==Modes || parents[j]==Factions || parents[j]==Tabs; }
    bool Enabled() const { return i%9!=8; }
    int Preference() const { return int(i/5%5)-2; }
    int Index() const { return int(i)-7; }
    std::string Key() const { return "profile.profiles["+std::to_string(Index())+"].EnableChallenge"; }
    U Select() const { return i%13==7?2:1; }
    U Tab() const { return (i/3)&1; }
    U Mode() const { return (i/7)%3; }
    U Faction() const { return (i/17)%5; }
    int Status() const { return int(i/5%8)-2; }
    unsigned short Min() const { return static_cast<unsigned short>(i*11); }
    unsigned short Max() const { return static_cast<unsigned short>(65535-i*7); }
    unsigned short PlayerRating() const { return i%3?static_cast<unsigned short>(44*i):0; }
    bool Maps() const { return i%17!=8; }
    U Seed() const { return i*0x13254af3u; }
    U Ticks() const { return i*0xd182b9efu; }
    const char* Name() const { return i%3?"Trial":"Long synthetic name for ranked menu"; }
    const char* Arg() const { return i%3?"":"long handler argument"; }
};
inline Trial trial{};
inline std::string Lookup(const char* table,const char* key) {
    Check(!std::strcmp(table,"pc_matchmaking_messages"));
    std::printf(" loc(%s)",key);
    if (!std::strcmp(key,"searching")) return "looking between %u and %u";
    if (!std::strcmp(key,"your_rating")) return "Your rating is %u";
    if (!std::strcmp(key,"your_rating_loading")) return "Rating %% not known";
    return std::string("localized ")+key;
}
inline void Refresh(U id,bool enabled) { std::printf(" refresh%u.%d",id,int(enabled)); }
inline void CheckRadio(U id) { std::printf(" radio%u",id); }
inline void Game(const char* map,const char* scenario,const char* name,const char* victory,
                 U ticks,U dlc,int mode,int faction,bool challenge) {
    std::printf(" game(%s,%s,%s,%s,%u,%u,%d,%d,%d)",map,scenario,name,victory,ticks,dlc,
                mode,faction,int(challenge));
}
inline void State(bool init,bool active,bool visible,bool challenge,bool session,bool transition,
                  int mode,int faction,int tab,U shown,U enabled,U checked,U ranked,U unranked,int stored) {
    std::printf(" |%d%d%d%d%d%d.%d.%d.%d/%x,%x,%x,%x,%x,%d",int(init),int(active),int(visible),
                int(challenge),int(session),int(transition),mode,faction,tab,shown,enabled,checked,
                ranked,unranked,stored);
}
template<class Probe> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):1024;
    Probe p;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        p.Start();
        p.Activate(true);
        p.Dump();
        if (!trial.Controller()) {
            auto click=[&](U action,U key=1) {
                std::printf(" >%d",int(p.Dispatch(action,key)));
            };
            click(trial.Tab()?10:9,i%4);
            if (trial.Mode()) click(6+trial.Mode(),trial.Select());
            if (trial.Faction()) click(2+trial.Faction(),trial.Select());
            click(11,trial.Select());
            click(12,trial.Select());
            click(13);
            p.Dump();
            click(0,trial.Select());
            p.Dump();
            p.Status();
            p.Dump();
            if (trial.Matched()) p.Matched();
            else if (i%2) click(1,trial.Select());
            else click(2,trial.Select());
            p.Dump();
            p.Activate(false);
            p.Activate(true);
            p.Activate(false);
            p.Dump();
        }
        p.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace rankedmenu
