#pragma once
#include "mainmenu_fixture.h"

namespace maininput {
using mainmenu::U;
using mainmenu::Check;
enum Item { Campaign,Skirmish,Multi,Extras,DLC,Tooltip,Source,Count };
constexpr const char* names[]{"g_campaign_options","g_skirmish_options","g_multiplayer_options",
                              "g_extras_options","DLC_check","label_tooltip","rb_campaign"};
constexpr U ids[]{0,1,2,3,4,10,14,15,16,17,18,19,21,22,23,24};
constexpr char setup[]=R"(
function import(name)
    assert(name=='/lua/ui/frontendsettings.lua')
    if i%5==0 then return {} end
    local movie=i%5==1 and 'C' or ('/movies/credits_'..i..'.usm')
    return {frontend_settings={credits_movie=movie}}
end
)";
struct Case {
    U i;
    bool Controller() const { return i&1; }
    bool Enabled() const { return i&2; }
    bool Ready() const { return i&4; }
    bool Open() const { return i&8; }
    bool Allow() const { return i&16; }
    bool Pause() const { return i%3==1; }
    bool Accept() const { return i%7!=2; }
    bool Backdrop() const { return i%4<2; }
    bool Has(Item j) const { return j==Tooltip ? i%6!=3:j!=DLC || i%5!=2; }
    int Type() const { return i%3==2 ? 16 : int((i/8)%20+1); }
    int Button() const { return (i/16)%3==0 ? 0:(i/16)%3==1 ? 2:int((i/32)%15); }
    const char* Arg() const {
        constexpr const char* groups[]{names[0],names[1],names[2],names[3],"G_campaign_options",
                                        "g_skirmish_options ","","g_extra"};
        return groups[(i/7)%8];
    }
    const char* SourceName() const { return i%3?"rb_campaign":"btn_skirmish_support_long"; }
};
inline Case trial{};
inline std::string Lookup(const char* table,const char* key) {
    std::string value=table?std::string(table)+"."+key:key;
    std::printf(" loc(%s)",value.c_str());
    return trial.i%3==2?"["+value+"]":value;
}
inline void Prompt(const char* message,const char* yes,const char* no,bool confirm) {
    std::printf(" prompt(%s|%s|%s|%d)",message,yes,no?no:"",int(confirm));
}
inline void State(bool show) { std::printf(" menu%d",int(show)); }
inline void Choice(const char* key,int mode,bool value) {
    std::printf(" %s%d/%d",key,mode,int(value));
}
inline bool Open(int mode) { Choice("open",mode,trial.Open());return trial.Open(); }
inline void Movie(const char* path) { std::printf(" movie(%s)",path); }
inline void Saved(int mode,bool campaign,bool show) {
    std::printf(" saved%d/%d/%d",mode,int(campaign),int(show));
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):2048;
    Probe probe;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        probe.Start();
        for (auto id:ids) {
            std::printf(" %u:",id);
            const bool result=probe.Dispatch(id);
            std::printf("=%d",int(result));
        }
        std::printf(" %x [%s]\n",probe.Mask(),probe.Label());
    }
    return 0;
}
} // namespace maininput
