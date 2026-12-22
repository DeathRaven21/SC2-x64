#pragma once
#include "skirmishflags_fixture.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace scoreboard {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"scoreboard %d\n",line);std::abort(); }
}
enum Type { Init, Actions, Counters };
enum Node : U {
    Group,Team,Name,Score,Mic,Background,Muted,TeamColor,Faction,Ping,Sim,Stride,
    Bg=8*Stride,Card,PingTitle,SimTitle,Title,Challenge,Button,Message,Back,Frame,Multiplier,Count
};
constexpr const char* actions[]{"RequestMuteToggle","CollapseScore","RequestBet",
                                "ScoreButtonHandler","ScoreAnalogHandler","CloseScoreMenu"};
inline std::string Key(U k) {
    constexpr const char* fixed[]{"bg","a_view_gamercard","label_ping","label_sim","label_scoreboard",
        "g_challenge","b_challenge","label_challenge","bg_challenge","challenge_bg","label_multiplier_number"};
    constexpr const char* fmt[]{"g_player%u","p%u_team","p%u_name","p%u_score","p%u_mic","p%u_bg",
                                "p%u_mic_muted","p%u_teamcolor","p%u_faction","p%u_ping","p%u_sim"};
    if (k>=Bg) return fixed[k-Bg];
    char key[64];
    std::snprintf(key,sizeof key,fmt[k%Stride],k/Stride+1);
    return key;
}
struct Trial {
    U i;
    Type type;
    bool Pad() const { return type!=Counters && (i&1); }
    bool World() const { return type!=Init || i%47!=45; }
    bool Campaign() const { return type==Init && i%43==19; }
    bool Loads() const { return World() && !Campaign(); }
    const char* Alias() const { return Pad()?"score":"pc_ingame_scoreboard"; }
    U Rows() const { return 1+i/2%8; }
    U Armies() const { return type==Init?((i>>4)%11):Rows(); }
    int Focus() const { return int((i/3)%(Armies()+1))-1; }
    bool Civilian(U n) const { return type==Init && (i+5*n)%7<2; }
    int Race(U n) const { return int((i+n)%4); }
    std::string Player(U n) const {
        return ((n+i)%2?"Name of an army with a long label ":"Player ")+std::to_string(n);
    }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Multi() const { return type==Counters?i%7!=0:bool(i&16); }
    bool Hidden() const { return type==Actions && i%9==7; }
    bool Human(U n) const { return (i+3*n)%5!=1; }
    bool Observer(U n) const { return (i+5*n)%13==9; }
    U PlayerId(U n) const { return n?41+n:0; }
    int TeamId(U n) const { return int((i+2*n)%5)-1; }
    int Color(U n) const { return int((i+n)%5); }
    const char* Victory() const {
        constexpr const char* values[]{"demoralization","domination","sandbox","Domination-extra","DEMORALIZATION",""};
        return values[(i>>3)%6];
    }
    bool Has(U k) const { return k>=Bg || k/Stride<Rows(); }
    bool Shown(U k) const { return (i+3*k)%7!=0; }
    int Bottom() const { return 400+int(i%87); }
    U Rounds() const { return (i/8)%7; }
    U Source() const { return i%4==1?255:(i%4==2?17:0); }
    int Request() const { return i%6==5?2:0; }
    bool CanBet() const { return i%9!=7; }
    bool FreeFocus() const { return i%11==4; }
    bool Eliminated(U j) const { return (i+j*3)%7==4; }
    bool Online(U id) const { return (i+id)%7!=5; }
    bool Connected(U id) const { return (i+id)%9!=7; }
    float Latency(U id) const { return float((i+id*3)%319)+.75f; }
    int Speed(U id) const { return int((i+id)%17)-8; }
    U Target() const { return i/7%Rows(); }
};
inline Trial trial{};
inline std::string TextLookup(const char* group,const char* key) { return std::string(group)+"/"+key; }
inline void Loaded(const char* alias,const char* name) {
    Check(!std::strcmp(alias,trial.Alias()) && !std::strcmp(name,"ingame_scoreboard"));
    std::printf(" load");
}
inline void Removed(const char* alias) { Check(!std::strcmp(alias,trial.Alias()));std::printf(" remove"); }
inline void Player(int id,const char* name,int score,const char* flag,const char* faction,
                   bool muted,int army,int team,bool mic) {
    std::printf(" p%d[%s|%d|%s|%s]%d,%d,%d,%d",id,name,score,flag,faction,muted,army,team,mic);
}
inline void Item(U i,bool visible,const std::string& text,const std::string& image,U fill) {
    if (i<Bg && !trial.Has(i)) return;
    std::printf("%d",visible);
    if (!text.empty()) std::printf("[%s]",text.c_str());
    if (!image.empty()) std::printf("<%s>",image.c_str());
    if (fill) std::printf("%x",fill);
}
inline void State(bool active,bool multi,bool visible,int bottom,U count,int selected) {
    std::printf(" |%d%d%d:%d %u %d",active,multi,visible,bottom,count,selected);
}
inline void Form(const char* name,const char* category,const char* help,U n) {
    Check(!std::strcmp(category,"<global>"));
    Check(!std::strcmp(name,n?"UIToggleScoreboard":"UpdateUIScore"));
    Check(!std::strcmp(help,n?"UIToggleScoreboard - Called when scoreboard toggle is requested ":
                             "UpdateUIScore - Updates the score for a particular player index."));
}
inline void Playing(const char* cue) { std::printf(" cue{%s}",cue); }
inline void WorldHidden(bool hide) { std::printf(" world%d",hide); }
inline void Listening(bool enabled) { std::printf(" listen%d",enabled); }
inline void Start() { std::printf(" start"); }
inline void Focus(bool active) { std::printf(" focus%d",active); }
inline std::array<bool,256> muted{};
inline U Bits(float value) { U word;std::memcpy(&word,&value,4);return word; }
inline bool HasVoice(U player) { return (player+trial.i)%4!=0; }
inline bool MutedState(U player) { return muted.at(player); }
inline void SetMuted(U player,bool value) {
    std::printf(" mute%u.%d",player,value);
    if (player<muted.size()) muted[player]=value;
}
inline void Bet() { std::printf(" request"); }
struct Event {
    int key=0,button=14,type=5,axis=0,x=0,y=0;
};
template<class T> void ExerciseActions(T& t) {
    t.Script("UIToggleScoreboard()");
    t.Snapshot();
    t.Script("UpdateUIScore(0,88) UpdateUIScore(9,33)");
    for (U j=0;j<trial.Rows();++j) {
        int score=int((j*37+trial.i)%19)-3;
        std::string code="UpdateUIScore("+std::to_string(j+1)+","+std::to_string(score)+")";
        t.Script(code.c_str());
        if (j==0) t.Script(code.c_str());
    }
    t.Snapshot();
    if (trial.Pad()) {
        for (auto e:{Event{0,14,12,2,0,-9000},Event{0,14,12,1,0,-7849},Event{0,14,12,1,7849,-9000},
                     Event{0,14,11,1,0,-9000},Event{0,14,12,1,-7848,-7850},Event{0,14,12,1,0,-32768}})
            t.Dispatch(4,e);
        t.Snapshot();
        t.Dispatch(4,Event{0,14,12,1,0,9000});
        t.Dispatch(3,Event{0,2,13});
        t.Dispatch(3,Event{0,0,13});
        t.Dispatch(3,Event{0,(trial.i&2)?1:3,13});
    } else {
        t.Dispatch(1,Event{2});
        t.Dispatch(1,Event{1});
    }
    t.Snapshot();
    t.Script("UIToggleScoreboard()");
    t.Close();
}
template<class T> void ExerciseCounters(T& t) {
    for (U j=0;j<muted.size();++j) muted[j]=(trial.i+j)%2;
    t.Configure();
    t.Tick(1.f);
    t.Script("UIToggleScoreboard()");
    t.Script("UpdateUIScore(2,72)");
    t.Tick(.5f);
    t.Clock();
    t.Dispatch(2,Event{2},Button);
    t.Dispatch(2,Event{1},Button);
    t.Speak(911);
    t.Speak(trial.PlayerId(trial.Target()));
    t.Tick(.25f);
    t.Clock();
    t.Snapshot();
    for (U j=0;j<trial.Rows();++j) {
        t.Dispatch(0,Event{2},j*Stride+Mic);
        t.Dispatch(0,Event{1},j*Stride+Mic);
    }
    t.Tick(1.25f);
    t.Tick(.5f);
    t.Tick(.125f);
    t.Clock();
    t.Tick(.75f);
    t.Clock();
    t.Snapshot();
    t.Script("UIToggleScoreboard()");
    t.Tick(1.f);
    t.Clock();
}
template<class T,Type type=Init> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):2048;
    T test;
    for (U i=0;i<count;++i) {
        trial={i,type};
        std::printf("%u",i);
        test.Begin();
        if constexpr (type==Actions) ExerciseActions(test);
        else if constexpr (type==Counters) ExerciseCounters(test);
        else if (trial.Loads()) test.Snapshot();
        test.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace scoreboard
