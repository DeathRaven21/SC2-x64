#pragma once
#include "mainmenu_fixture.h"

namespace skirmishflow {
using mainmenu::U;
using mainmenu::Check;
using mainmenu::Service;
constexpr char script[]=R"lua(
function import(path)
    if path=='/lua/ui/lobby/aiNames.lua' then return {ainames={uef={},cybran={},illuminate={}}} end
    assert(path=='/lua/ui/lobby/lobbyOptions.lua')
    return {globalOpts={
        {key='key1',help='h',label='l',pref='other',ui_index=3,default=2,
         values={{key='first',text='v',help='h'},{key='second',text='v',help='h'}}},
        {key='long_key_for_test',help='h',label='l',pref='other',ui_index=2,default=1,
         values={{key='third',text='v',help='h'}}}
    }}
end
function doscript(path,env)
    if path:sub(1,6)=='/maps/' then
        local id=path:match('/maps/(.-)/')
        env.ScenarioInfo={name=id,type='skirmish',size={},StartPositions={},Configurations={standard={teams={}}}}
    end
end
function setup(i)
    before={key1='existing',LastScenario='stored'}
    profile={profiles={[i%5-1]={options=before}}}
    if i%7==5 then profile=nil end
end
)lua";
enum Item { Title,Game,Chat,Mic,MapList,Type,ChatGroup,Observe,Option,Ping,Control,X,
            Arrows,MapArrows,Tag,Launch,L1,R1,L2,R2,L3,R3,Y,M1,M2,M3,M4,M5,M6,M7,M8,Count };
constexpr const char* names[]{
    "label_title","mp_game_name","label_chat_area","i_voicechat","lb_mapsel_dropdown","g_gametype",
    "left_g_chat_body","g_observers","g_option8_child","g_test_ping","g_control_group","g_context_x",
    "g_gametype_arrows","g_map_arrows","g_gamertag","btn_launch","set1_leftarr","set1_rightarr",
    "set2_leftarr","set2_rightarr","set3_leftarr","set3_rightarr","g_context_y",
    "p1_micon","p2_micon","p3_micon","p4_micon","p5_micon","p6_micon","p7_micon","p8_micon"
};
struct Case {
    U i;
    bool Controller() const { return i&1; }
    bool Hosting() const { return i&2; }
    int Mode() const { return int((i>>2)%3); }
    int Extra() const { return i&16?1:0; }
    bool DLC() const { return i&32; }
    bool Changed() const { return i&64; }
    bool Dialog() const { return i%7==2; }
    bool Selector() const { return i%3==1; }
    bool Exclusions() const { return i%5<2; }
    bool Active() const { return i%9!=2; }
    bool MissingSession() const { return i%11==8; }
    bool Current() const { return i%13!=9; }
    bool Maps() const { return i%7!=4; }
    bool Packs() const { return i%5!=3; }
    U Index() const { return i+4567; }
    U Slot() const { return i%8; }
    const char* TitleText() const { return i%3?"A long game name for a skirmish":"SC"; }
    bool Has(U n) const { return n==Title || n==Mic || n==MapList || n==Type || n>=Y || (i+n)%10!=4; }
    bool Visible(U n) const { return ((i*2654435769u)>>n)&1; }
    std::string Verify() const {
        const bool valid=!MissingSession() && Current();
        const bool saved=i%7!=5;
        const char* map=saved && valid && Maps()?(Hosting()?"beta":"alpha"):"stored";
        return std::string("assert(before.key1=='")+(saved?"second":"existing")+
            "' and before.long_key_for_test=="+(saved?"'third'":"nil")+" and before.LastScenario=='"+map+"')";
    }
};
inline Case trial{};
inline int Integer(const char* key,int fallback) {
    Check(!std::strcmp(key,"profile.current") && !fallback);
    return int(trial.i%5)-1;
}
inline void Submit(U index,bool dlc) { std::printf(" submit(%u,%d)",index,int(dlc)); }
inline void Focus(const char* name) { std::printf(" focus(%s)",name); }
inline void Texture(const char* name) { std::printf(" tex(%s)",name); }
inline void Select(int slot) { std::printf(" select(%d)",slot); }
inline void Warning(const char* message,const char* ok) { std::printf(" warning(%s,%s)",message,ok); }
inline void Scene(const char* map) { std::printf(" display(%s)",map?map:"none"); }
inline std::string Lookup(const char* table,const char* key) {
    return table?std::string(table)+"."+key:key;
}
inline void Status(U mask,bool active,bool visible,bool nav,bool changed,bool rings,
                   int mode,int extra,U local,U flags,const std::string* text) {
    std::printf(" %08x/%d%d%d%d%d/%d/%d/%u/%x[%s][%s][%s]",mask,int(active),int(visible),int(nav),
                int(changed),int(rings),mode,extra,local,flags,text[0].c_str(),text[1].c_str(),text[2].c_str());
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):1024;
    Probe probe;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        probe.Start();
        if (i%4<2) probe.Activate(false);
        probe.Activate(true);
        probe.Dump();
        if (i%17==3) { probe.Activate(true);probe.Dump(); }
        probe.Activate(false);
        probe.Dump();
        probe.Activate(false);
        probe.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace skirmishflow
