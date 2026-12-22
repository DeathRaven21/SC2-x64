#pragma once
#include "mainmenu_fixture.h"

namespace skirmishpad {
using mainmenu::U;
using mainmenu::Check;
constexpr auto script=R"lua(
function LOC(key) return key end
function import(path)
    if path=='/lua/ui/lobby/aiNames.lua' then return {ainames={uef={},cybran={},illuminate={}}} end
    assert(path=='/lua/ui/lobby/lobbyOptions.lua')
    local values={{key='a',text='A',help=''},{key='b',text='B',help=''},{key='c',text='C',help=''}}
    return {globalOpts={{key='Victory',label='win',help='',pref='',ui_index=1,default=1,values=values},
                        {key='NoRushOption',label='time',help='',pref='',ui_index=2,default=2,values=values}}}
end
lobby={aitypes={{key='easy',name='Easy'},{key='hard',name='Hard'}}}
function doscript(path,env)
    if path=='/lua/ui/lobby/aitypes.lua' then env.aitypes=lobby.aitypes;return end
    if not string.find(path,'_scenario.lua') then return end
    env.ScenarioInfo={name=string.sub(path,7,7),type='skirmish',size={256,256},mappack=0,
        StartPositions={ARMY_1={1,0,2}},Configurations={standard={teams={{name='FFA',armies={'ARMY_1'}}}}}}
end
)lua";
constexpr const char* maps[]{"alpha","beta","gamma"};
inline std::string Path(U i) { return std::string("/maps/")+maps[i]+"/"+maps[i]+"_scenario.lua"; }
enum Id { Origin,Target,Context,Count };
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Button() const { return i&1; }
    int Type() const { return Button()?(i%11?16:13):(i%17?12:19); }
    U Pressed() const { return (i>>1)%9; }
    U Axis() const { return i%5?1:4; }
    int X() const {
        constexpr int x[]{-32768,-7850,-7849,-64,0,7849,7850,32767};
        return x[(Mix()>>13)&7];
    }
    int Y() const {
        constexpr int y[]{-32768,-7850,-7849,0,20,7849,7850,32767};
        return y[(Mix()>>20)&7];
    }
    int SampleY() const { return (Mix()>>14)%3?32760:-32760; }
    U Trigger() const { constexpr U t[]{0,25,49,50,120};return t[(Mix()>>10)%5]; }
    bool Blocked() const { return (Mix()>>21)%3==1; }
    bool Host() const { return (Mix()>>23)&1; }
    bool Multi() const { return (Mix()>>18)&1; }
    bool Human(U j) const { return !j || ((Mix()>>(14+j))&1); }
    U Row() const { return (i/18)%9; }
    U Index() const { return (Mix()>>16)%4+1; }
    U InitialMap() const { return (Mix()>>22)%3; }
    const char* TargetName() const {
        constexpr const char* names[]{"set1_bg","SET2_BG","set3_bg","set4_bg","g_name_4","another target group"};
        return names[(Mix()>>17)%6];
    }
    const char* Name(U j) const { return j==Origin?"origin":j==Target?TargetName():"g_context_y"; }
};
inline Trial trial{};
inline void Sound(const char* path) { std::printf(" cue[%s]",path); }
inline void Refresh(const char* name,U value) { std::printf(" refresh[%s/%u]",name,value); }
inline void Launch() { std::printf(" launch"); }
inline void Leave() { std::printf(" leave"); }
inline void Main(bool show) { Check(show);std::printf(" main"); }
inline void Exclusions() { std::printf(" exclusions"); }
inline void Dialog() { std::printf(" confirm"); }
inline void Popup(U mode,U id,bool added) { std::printf(" popup%u/%u/%d",mode,id,int(added)); }
inline void Seat(int index) { std::printf(" seat%d",index); }
inline void Start(U id,U value) { std::printf(" start%u/%u",id,value); }
inline void Map() { std::printf(" map"); }
inline void Submit(U id,const char* key,const char* path) { std::printf(" submit%u[%s/%s]",id,key,path); }
inline void Options(int a,int b) { std::printf(" options%d/%d",a,b); }
inline void ShowStarts(U id) { std::printf(" marker%u",id); }
inline void State(bool result,U row,bool blocked,U selected,U mask) {
    std::printf(" |%d/%u/%d/%u/%x",int(result),row,int(blocked),selected,mask);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):8192;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Input();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishpad
