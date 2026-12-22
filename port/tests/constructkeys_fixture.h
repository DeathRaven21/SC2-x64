#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace constructkeys {
using U=unsigned;
enum { Tab=0,Slot=3,Radio=13,Button=16,Background=26,Count };
inline void Check(bool value) { if (!value) std::abort(); }
inline std::string Key(U i) {
    if (i<Slot) return "buildmode_tab"+std::to_string(i+1);
    if (i<Radio) return "buildmode_slot"+std::to_string(i-Slot+1);
    if (i<Button) return "rb_tab_"+std::to_string(i-Radio+1);
    if (i<Background) return "buildbar_slot"+std::to_string(i-Button+1);
    return "buildmode_bg";
}
struct Trial {
    U n;
    bool Enabled() const { return n%4<2; }
    bool Builder() const { return n%13!=5; }
    bool Hud() const { return n%9!=7; }
    bool Shown(U i) const { return (n+i*7)%9>=2; }
    // Stock layouts always provide a radio for each numbered key table.
    bool Present(U i) const { return (i>=Radio && i<Button) || (n+3*i)%17!=9; }
    bool Split() const { return n%3==2; }
    bool Checked(U i) const { return Radio<=i && i<Button && i-Radio==(n/4)%4; }
    const char* Unit(U i) const {
        static const char* units[]{"uua","uub","uuc","uud","uue","uuF","uug","uuh",nullptr,"uua"};
        return units[(i+n/13)%10];
    }
    std::string Init() const {
        static const char* tables[]{
            "{}",
            "{builder={[1]={A='uua',S='uub',Q='uuc'},[2]={E='uud',R='uue'},[3]={F='uuf',G='uug'}}}",
            "{builder={K='uua',L='uub',M='uuc',N='uud'}}",
            "{builder={[1]={U='uug',V='uuh'}}}",
            "{builder={[2]={W='uua'},[3]={Y='uub',Z='uug'}}}",
            "{builder={}}",
            "{other={K='uua'}}",
            "{builder={[1]={D='uua'},[2]={T='uua'}}}"
        };
        return std::string("trace='' local keys=")+tables[(n/3)%8]+
            " function import(name) if name=='/lua/ui/game/buildmodedata.lua' then "
            "trace=trace..'d' return {buildModeKeys=keys} end "
            "assert(name=='/lua/ui/game/buildmode.lua',name) trace=trace..'m' "
            "return {IsInBuildMode=function() trace=trace..'i' return "+
            (Enabled()?"true":"false")+" end} end";
    }
};
inline void Report(bool visible,bool child,const char* text) { std::printf(" %u%u:%s",visible,child,text); }
} // namespace constructkeys
