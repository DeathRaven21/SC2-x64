#pragma once
#include "campaignmenu_fixture.h"
#include <vector>

namespace campaigninput {
using campaignmenu::U;
using campaignmenu::Case;
using campaignmenu::Check;
inline constexpr const char* names[]{"x","label_x_context","btn_difficulty","skip_nis_check",
                                    "progress_control_long_name","label_tooltip","g_rings","source_faction_large"};
enum { X,Label,Difficulty,Skip,Marker,Tooltip,Rings,Source,Count };
struct Trial {
    U i;
    bool Has(int id) const { return id==Source || (i+7*id)%13<10; }
    bool Marked() const { return (i&16)!=0; }
    const char* Faction() const {
        constexpr const char* names[]{"Tutorial","Illuminate","tutorial","UEF","Cybran","Very long faction name"};
        return names[i%6];
    }
    const char* Progress() const {
        constexpr const char* args[]{"progress_control_long_name,2","progress_control_long_name,-1",
            "progress_control_long_name,0006,discard","other,3","progress_control_long_name,,1",
            "progress_control_long_name,xyz","other,0","progress_control_long_name,  +8"};
        return args[(i/2)%8];
    }
    U Key() const { return (i/8)%3; }
    U Button() const {
        constexpr U buttons[]{0,3,4,5,9,14,2};
        return buttons[(i/3)%7];
    }
    int Stick() const {
        constexpr int stick[]{-32768,-7851,-7850,-7849,-1,0,1,7849,7850,7851,32767};
        return stick[(i/5)%11];
    }
    U Type(U action) const {
        return action==1 ? (i%7?12:16) : i%4?16:13;
    }
    U Axis() const { return i%3?1:2; }
    const char* Arg(U action) const {
        return action==3?Faction():action==9?Progress():i%2?"":"ignored long by value argument";
    }
};
inline void Evict(const char* s) { std::printf(" evict(%s)",s); }
inline void Cue(const char* s) { std::printf(" cue(%s)",s?s:"<nil>"); }
inline void Back(const char* s) { std::printf(" back(%s)",s); }
inline void Select(int index,int requested) { std::printf(" op%d>%d",index,requested); }
inline void Refresh(int level) { std::printf(" difficulty%d",level); }
inline void Faction(const char* s) { std::printf(" faction(%s)",s); }
inline std::string Localize(const char* table,const char* control) {
    std::printf(" tooltip(%s,%s)",table,control);
    return std::string("localized ")+control;
}
inline void Text(const char* value) { std::printf(" text(%s)",value); }
inline void Result(U i,U accepted) { std::printf(" %u:%u",i,accepted); }
inline void Finish(U mask,bool checked,bool skip,bool navigation,bool menu,bool list) {
    std::printf(" %x/%u/%u/%u/%u/%u",mask,unsigned(checked),unsigned(skip),
                unsigned(navigation),unsigned(menu),unsigned(list));
}
} // namespace campaigninput