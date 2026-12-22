#pragma once
#include "skirmishsettings_fixture.h"

namespace skirmishoptiondisplay {
using mainmenu::U;
using mainmenu::Check;
using skirmishsettings::script;
enum { First=0,Mode=10,GameTag,DelayTag,MapList,Context,Count };
inline std::string Name(U id) {
    if (id<Mode) return "value"+std::to_string(id+1);
    constexpr const char* names[]{"label_gametype","set2_label","set3_label","lb_mapsel_dropdown","g_context_y"};
    return names[id-Mode];
}
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Controller() const { return i&1; }
    bool Has(U j) const { return j==Context || (Mix()>>(2*j))%5!=1; }
    bool Map() const { return i%9!=4; }
    U Row() const { return (Mix()>>16)%13; }
    U FirstRow() const { return (Mix()>>7)%7; }
    U Height() const { return (Mix()>>10)%115+18; }
    std::string Title(U row) const { return "Title "+std::to_string(row%9); }
    bool Enabled(U j) const { return (Mix()>>(j+12))&1; }
    const char* Victory() const { return Enabled(0)?"sandbox":"missing"; }
    int UnitCap() const { return Enabled(1)?1000:245; }
    const char* Spawn() const { return Enabled(2)?"fixed":"random"; }
    const char* Delay() const { return Enabled(3)?"Off":"10"; }
    const char* Fog() const { return Enabled(4)?"Explored":"On"; }
    int Speed() const { return Enabled(5)?5:0; }
    const char* Prebuilt() const { return Enabled(9)?"On":"Off"; }
    std::string Build() const {
        std::string s="build("+std::to_string(i)+")";
        if (i&2) s+=" opts[3].key='Unknown'";
        if (i&4) s+=" opts[10].key='Victory' opts[10].values[1].key='sandbox'";
        if (i&8) s+=" opts[8].values[2].key='None'";
        if (i&16) s+=" opts[2].ui_index=0";
        if (i&32) s+=" opts[1].values[1].key='sandbox'";
        return s;
    }
};
inline Trial trial{};
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"skirmish_menu"));
    if (!std::strcmp(key,"gametype_tag")) return "Game ";
    Check(!std::strcmp(key,"delay_combat_tag"));
    return "Delay ";
}
inline void Preview(const char* id) { std::printf(" preview[%s]",id); }
inline void State(int selected,U first,const char* id) {
    std::printf(" |%d/%u/%s",selected,first,id);
}
inline void Label(const std::string& value) { std::printf(" [%s]",value.c_str()); }
inline void Value(int n) { std::printf(" %d",n); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Copy(i%10);
        engine.Display();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishoptiondisplay
