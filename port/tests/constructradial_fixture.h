#pragma once
#include "constructionbar_fixture.h"

namespace worldselect {
enum {
    Name=8,Mass,Energy,Time,Description,Info,Pause,Indicators,Buttons,
    Marker,Button=Marker+3,Child=Button+3,Count=Child+3
};
inline constexpr const char* labels[]{
    "item_1","item_2","item_3","item_4","item_5","item_6","item_7","item_8",
    "label_unit_name","label_mass_cost","label_energy_cost","label_time_cost",
    "label_unit_descript","infopane_main","g_pause_repeat","g_additional_y",
    "g_additional_buttons","add_y_01","add_y_02","add_y_03",
    "add_01","add_02","add_03","mark1","mark2","mark3"
};
inline U Icon(U n,U i) {
    if (n%5==1) return i%8+1;
    if (n%5==2) return (i+n)%3;
    if (n%5==3) return ~0u;
    return (i*7+n)%11;
}
inline U Page(U n,U i) {
    if (n%7==4) return 0;
    if (n%7==5) return i%2?~0u:1;
    return (i+n)%3;
}
inline U Initial(U n) { return (n/5)%5; }
inline bool Attached(U n,U i) {
    if (i<8) return n%9!=1 || i!=(n/9)%8;
    return i!=Indicators+n%3 || n%4!=1;
}
inline bool OtherArmy(U n) { return n%17==4; }
inline U refresh=0;
inline void Begin(U n) { refresh=0;std::printf("%u",n); }
inline void Queue() { std::printf(" q"); }
inline void Tooltip() { std::printf(" t"); }
inline void Report(bool filled,bool active,U page,bool selected) {
    std::printf(" [%u%u %x %u %u",filled,active,page,selected,refresh);
}
inline void Choice(U ordinal,const char* texture) { std::printf(" %x:%s",ordinal,texture); }
inline void Caption(const char* text) { std::printf(" :%s",text); }
inline void Flag(bool shown,bool enabled,U state) { std::printf(" %u%u%u",shown,enabled,state); }
inline void End() { std::printf("]"); }
} // namespace worldselect
