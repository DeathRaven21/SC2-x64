#pragma once
#include "customaisave_fixture.h"

namespace customaishow {
using namespace customaiowners;
using customaisave::Trial;
inline void Bind(const char* name,U action) { std::printf(" +%s%u",name,action); }
inline void Drop(const char* name) { std::printf(" -%s",name); }
inline void Remove(const char* name) { std::printf(" remove%s",name); }
inline void Visibility(bool visible) { std::printf(" visible%u",U(visible)); }
inline void State(int slot,bool initialized,bool open,bool visible,bool skip,U left,U top,
                  U selected,U list,bool dropdown,U items,U options,U requests) {
    std::printf(" slot%d %u%u%u%u xy%u,%u %u:%u/%u+%u n%u/%u",slot,U(initialized),U(open),
                U(visible),U(skip),left,top,selected,list,U(dropdown),items,options,requests);
}
// A custom profile may be outside the visible list. All other selection
// keys must be valid when the original menu submits a player.
inline constexpr char validOptions[]=R"lua(
for _,group in ipairs(options) do
    for _,item in ipairs(group.catname and group[1] or group) do
        if item.key=="plan" then item.reloadrequest=nil end
    end
end
)lua";
inline bool Active(Trial t) { return t.i%5!=2; }
inline bool Visible(Trial t) { return t.i%3==1; }
inline bool SceneActive(Trial t) { return t.i%7!=1; }
inline int Selected(Trial t) { return int((t.i/3)%3); }
inline U Key(Trial t) { return (t.i/7)%3; }
inline bool BarActive(Trial t) { return t.i%4!=1; }
inline bool Accept(Trial t) { return t.i%4!=2; }

template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        customaisave::draws=0;
        customaisave::trial.i=i;
        Probe p;
        p.Test(customaisave::trial);
        std::puts("");
    }
    return 0;
}
} // namespace customaishow