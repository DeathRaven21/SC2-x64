#pragma once
#include "mainmenu_fixture.h"
#include <array>
#include <limits>

namespace mpsummary {
using mainmenu::U;
using mainmenu::Check;
enum Widget {
    Summary,Units,Resources,Research,Player1,Player2,Player3,Player4,
    Selected1,Selected2,Selected3,Selected4,Prompt,Leaderboard,Left,Right,
    Previous,Current,Detected,Loss,OtherPrevious,OtherCurrent,Count
};
inline constexpr const char* names[]{
    "rb_summary","rb_units","rb_resources","rb_research","g_player1","g_player2","g_player3","g_player4",
    "p1_selected","p2_selected","p3_selected","p4_selected","a","btn_leaderboards",
    "left_ranked","right_ranked","left_previous_rank","left_current_rank",
    "disconnect_detected_label","disconnect_loss_label","right_previous_rank","right_current_rank"
};
static_assert(std::size(names)==Count);
struct Trial {
    U i;
    bool Controller() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Replay() const { return i&8; }
    bool Pending() const { return i&16; }
    bool Open() const { return i&32; }
    bool Shown(int j) const { return ((i+1)*2654435769u)>>j&1; }
    bool LeftSide() const { return i&64; }
    bool Available() const { return i&128; }
    bool Won() const { return i&256; }
    bool Disconnected() const { return i&512; }
    std::array<float,4> Scores() const {
        auto inf=std::numeric_limits<float>::infinity();
        switch (i/64%7) {
        case 0:return {1550.8f,1572.1f,1900.4f,1840.3f};
        case 1:return {0.f,-.25f,-11.25f,3.f};
        case 2:return {0x1p31f,0x1.fffffep30f,-0x1p31f,.999999f};
        case 3:return {inf,-inf,std::numeric_limits<float>::quiet_NaN(),-0.f};
        default:return {i*.3f,i*1.5f,1111.33f,171.3f};
        }
    }
};
inline std::string DetailKey(U index,U table,U entry) {
    return std::string((index+table+entry)%4*9, char('a'+table))+std::to_string(entry);
}
inline void Erased(U key,U details,U remaining) {
    std::printf(" erase%u/%u/%u",key,details,remaining);
}
inline void Key(const char* key,unsigned category) { std::printf(" %s=%u",key,category); }
inline void Start(const char* platform,int team,unsigned sizes) {
    std::printf(" %s/%d/%u",platform,team,sizes);
}
inline void Raise(bool replay) { std::printf(" raise%d",replay); }
inline void Publish() { std::printf(" showSummary"); }
inline void Report() { std::printf(" query"); }
inline void Label(const char* name,const std::string& text) { std::printf(" %s[%s]",name,text.c_str()); }
inline void State(bool visible,bool pending,U widgetBits) {
    std::printf(" %u.%u.%x",unsigned(visible),unsigned(pending),widgetBits);
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        {
            Probe test(t);
            test.EraseRow();
            test.Initialize();
            test.Step(t.Open(),t.Pending());
            test.Step(true,false);
            test.Shutdown();
            test.Shutdown();
        }
        std::puts("");
    }
    return 0;
}
} // namespace mpsummary
