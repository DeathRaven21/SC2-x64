#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace summarymenu {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"summary menu check %d\n",line); std::abort(); }
}
constexpr const char* names[]{"StartNextOp","ScrollObjectivesUp","ScrollObjectivesDown",
    "QuitToMainMenu","RestartOp","SummaryJoystickAnalogHandler","SummaryJoystickButtonHandler"};
constexpr const char* elements[]{"g_summary","start","btn_nextop"};
constexpr auto command="UIShowCampaignSummary";
constexpr auto help="UIShowCampaignSummary - Shows the campaign summary screen.";
constexpr auto nextMap="campaign_mission_after_this_one";
struct Trial {
    U i;
    bool Pad() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Saved() const { return i&8; }
    bool Prompt() const { return i&16; }
    bool Paused() const { return i&32; }
    bool Next() const { return i%5!=2; }
    bool Profile() const { return i%7!=4; }
    int Phase() const { return int(i/3%15); }
    bool Restart() const { return i%11<6; }
    U Count() const { return i/5%16; }
    int Scroll() const { return Count()<=6?0:int((i/7)%(Count()-5)); }
    U Type(U j) const { return (i+j)%5?16:13; }
    U Key(U j) const { return ((i+j)%3)?1:2; }
    U Button(U j) const {
        constexpr U keys[]{0,3,5,2,14};
        return keys[(i+j)%5];
    }
    int Sample(U j) const {
        constexpr int values[]{0,0x1ea9,0x1eaa,-0x1ea9,-0x1eaa,-32768,32767};
        return values[(i+j)%7];
    }
};
inline void Loaded(const char* alias,const char* name) { std::printf(" load%s.%s",alias,name); }
inline void Removed(const char* alias) { std::printf(" remove%s",alias); }
inline void Draw(int scroll) { std::printf(" draw%d",scroll); }
inline void Result(bool accepted,int phase,bool pending,bool exit,int scroll) {
    std::printf(" %d.%d.%d.%d.%d",accepted,phase,pending,exit,scroll);
}
inline void State(bool active,bool visible,bool start,bool next,bool navigation,bool input) {
    std::printf(" s%d%d%d%d%d%d",active,visible,start,next,navigation,input);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Driver driver;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        driver.Start(t);
        driver.Show(t);
        for (U j=0;j<12;++j) driver.Event(t,t.Pad()?5+j%2:j%5,j);
        driver.Stop(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace summarymenu
