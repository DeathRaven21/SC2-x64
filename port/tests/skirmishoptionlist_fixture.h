#pragma once
#include "mainmenu_fixture.h"

namespace skirmishoptionlist {
using mainmenu::U;
using mainmenu::Check;
constexpr auto script=R"lua(
function LOC(key) return '['..key..']' end
function import(path)
    if path=='/lua/ui/lobby/lobbyOptions.lua' then return {globalOpts=opts} end
    assert(path=='/lua/ui/lobby/aiNames.lua')
    return {ainames={uef={},cybran={},illuminate={}}}
end
function build(i)
    opts={}
    for j,key in ipairs({'Victory','UnitCap','Victory','Long option key here','Other'}) do
        local index=({1,2,3,0,2})[j]
        local item={key=key,help='',label='Title',pref='',ui_index=index,
                    default=(i+j)%7-1,values={}}
        for k=1,math.floor(i/(j+2))%5 do
            item.values[k]={key='v'..k,text='Item '..j..' / '..k,help='Help'}
        end
        opts[j]=item
    end
end
)lua";
enum Id { List,Label,Other,Count };
constexpr const char* names[]{"lb_option","source","g_mapsel_dropdown"};
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Host() const { return i&1; }
    bool HasList() const { return i%11!=8; }
    bool Visible() const { return i&2; }
    bool ListSource() const { return i%5!=2; }
    int Selected() const { return int((Mix()>>13)%5)-1; }
    int Index() const { return int((i>>2)%6)-1; }
    int Key() const { return i%13?1:2; }
    int SelectKey() const { return i%7?1:2; }
    int Width() const { return int((Mix()>>14)%550)+118; }
    int Height() const { return int((Mix()>>12)%380)+160; }
    int Left() const { return int((Mix()>>4)%unsigned(Width())); }
    float Font() const { return 12.5f+float(i%9); }
    float Leading() const { return 1.5f+float(i%3); }
    std::string Argument() const {
        return std::string((i&16)?"                ":"")+std::to_string(Index());
    }
    const char* Option() const {
        constexpr const char* keys[]{"Victory","UnitCap","victory","Long option key here","Other"};
        return keys[(i>>5)%5];
    }
};
inline Trial trial{};
inline void Apply(bool initial,int cap) { Check(!initial && cap==500);std::printf(" apply"); }
inline void Display(int cap) { Check(cap==768);std::printf(" display"); }
inline void Lookup(int index,const char* key) { std::printf(" lookup%d[%s]",index,key); }
inline void State(bool result,bool list,bool other,int index,int selected,U first,
                  int left,int top,int right,int bottom) {
    std::printf(" |%d/%d%d/%d/%d/%u/%d/%d/%d/%d",int(result),int(list),int(other),
                index,selected,first,left,top,right,bottom);
}
inline void Choice(const char* text) { std::printf(" [%s]",text); }
inline void Value(int selected) { std::printf(" %d",selected); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.LookupOption();
        engine.Show();
        engine.Select();
        engine.Cycle(i&32);
        engine.Cycle(!(i&32));
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishoptionlist
