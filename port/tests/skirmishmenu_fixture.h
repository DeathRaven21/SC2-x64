#pragma once
#include "mainmenu_fixture.h"

namespace skirmishmenu {
using mainmenu::U;
using mainmenu::Check;
constexpr char script[]=R"lua(
function LOC(key) return '['..key..']' end
function import(path)
    if path=='/lua/ui/lobby/lobbyOptions.lua' then return {globalOpts=opts} end
    assert(path=='/lua/ui/lobby/aiNames.lua')
    return {ainames={uef={'Test','Guest','Test'},cybran={'Guest'},illuminate={}}}
end
function doscript(path,env)
    if path=='/lua/ui/lobby/aitypes.lua' then env.aitypes=lobby.aitypes end
end
function build(i)
    opts={}
    for j=1,i%7 do
        local key=j%2==1 and ('Long option name '..j) or ('k'..j)
        local item={key=key,help='Help '..j,label='Label '..j,pref='Preference'..j,values={}}
        if j%4~=0 then item.ui_index=4-j+0.5 end
        if j%3==1 then item.x360_override='override '..i end
        item.default=(i+j)%6-1
        for k=1,(i+j)%6 do
            item.values[k]={key='v'..(k%3),text='Choice '..k,help='Information about choice '..k}
        end
        opts[j]=item
    end
    lobby={aitypes={}}
    for j=1,i%4 do
        lobby.aitypes[j]={name='AI name '..j,key='type'..j,help='help'}
    end
end
)lua";
enum Item { Context=12,Dropdown,Count };
inline std::string Name(int index) {
    if (index==Context) return "g_context_y";
    if (index==Dropdown) return "lb_name_dropdown";
    return "p"+std::to_string(index<8?index+1:index-7)+(index<8?"_micon":"_bg");
}
struct Case {
    U i;
    bool Controller() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Preferences() const { return i%5!=2; }
    bool Has(int j) const { return j==Dropdown?i%10!=4:j<8 || j==Context || i%9!=U(j-7); }
    bool Pressed(int j) const { return (i>>((j-8)+3))&1; }
};
inline Case trial{};
inline int Integer(const char* key,int fallback) {
    Check(!std::strcmp(key,"profile.current") && !fallback);
    return int(trial.i%7)-2;
}
inline std::string Preference(const char* key,const char* fallback) {
    Check(!*fallback);
    std::printf(" read(%s)",key);
    constexpr const char* values[]{"v0","v1","v2","V2","invalid",""};
    return values[(trial.i/6)%6];
}
inline std::string Lookup(const char* table,const char* key) { return std::string(table)+"."+key; }
inline void ItemText(const std::string& s) { std::printf(" [%s]",s.c_str()); }
inline void Option(int current,int initial,int index) { std::printf(" %d:%d@%d",current,initial,index); }
inline void Movie(const char* path) { std::printf(" movie(%s)",path); }
inline void Refresh(const char* key) { std::printf(" refresh(%s)",key); }
inline void Slot(int id,bool state) { std::printf(" %d=%d",id,int(state)); }
inline void Level(int id,U value) { std::printf(" %d=%08x",id,value); }
inline void Status(bool visible,U hidden,U pressed,bool context,U counter) {
    std::printf(" %d/%x/%x/%d/%u",int(visible),hidden,pressed,int(context),counter);
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):1024;
    Probe probe;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        probe.Start();
        probe.Levels();
        probe.Load();
        probe.Dump();
        if (i%17==0) { probe.Load();probe.Dump(); }
        probe.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace skirmishmenu
