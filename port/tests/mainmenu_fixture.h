#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace mainmenu {
using U=std::uint32_t;
enum Item { Version,Wheel,Group,DLC,Count };
constexpr const char* names[]{"label_version","rs_menu_wheel","g_DLC","DLC_check"};
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"main menu line %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    bool Controller() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Available() const { return i&8; }
    bool Enabled() const { return i&16; }
    bool Has(int j) const { return i&(32u<<j); }
    bool Shown(int j) const { return (i*2654435769u)>>(28+j)&1; }
    const char* VersionName() const {
        constexpr const char* values[]{"Version","A localized version heading","","v%% %s"};
        return values[i/512%4];
    }
};
inline Trial trial{};
inline void Add(const char* name,U id) { std::printf(" +%s=%u",name,id); }
inline void Drop(const char* name) { std::printf(" -%s",name); }
inline void Load(const char* name,const char* file) { std::printf(" %s(%s)",name,file); }
inline void Remove(const char* name) { std::printf(" !%s",name); }
inline void Transition(bool yes) { std::printf(" %s",yes?"show":"hide"); }
inline std::string Localize(const char* table,const char* key) {
    std::printf(" %s.%s",table,key);
    return trial.VersionName();
}
inline void Service(const char* key,bool yes) { std::printf(" %s%u",key,U(yes)); }
inline void User(const char* value) { std::printf(" user(%s)",value); }
inline void Status(bool active,bool visible,bool navigation) {
    std::printf(" %u/%u/%u",U(active),U(visible),U(navigation));
}
inline void Controls(const std::string& label,int wheel,U mask) {
    std::printf(" [%s] %d/%u",label.c_str(),wheel,mask);
}
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):2048;
    Probe probe;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        probe.Start();
        for (bool show:{false,true,true,false,false,true,false}) probe.Activate(show);
        probe.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace mainmenu
