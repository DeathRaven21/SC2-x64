#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace constructscene {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
constexpr unsigned Count=67;
inline std::string Name(unsigned i) {
    if (i<13) return "buildqueue_"+std::to_string(i+1);
    if (i<26) return "addon_checkbox_"+std::to_string(i-12);
    if (i<30) {
        const char* names[]={"repeat_queue","pause_queue","buildbar_bg","label_unitcap"};
        return names[i-26];
    }
    if (i<50) {
        auto n=std::to_string((i-30)/4+1);
        const std::string names[]={"selectbar_slot_"+n,n+"_icon",n+"_idle",n+"_bg"};
        return names[(i-30)%4];
    }
    if (i==50 || i==51) return i==50?"repeat_check":"pause_check";
    return "child_"+std::to_string(i);
}
inline unsigned Parent(unsigned i) { return i<65?i-52:i-15; }
struct Trial {
    unsigned n;
    bool Pad() const { return n&1; }
    bool Visible() const { return !(n&2); }
    bool Active() const { return !(n&4); }
    bool Present(unsigned i) const {
        if (n<8 || i==26 || i==27 || i>=50) return true;
        return (n*17+i*7)%11>=2;
    }
    bool Shown(unsigned i) const { return (n+3*i)%5!=3; }
    bool Enabled(unsigned i) const { return (n+i)%7!=1; }
    unsigned State(unsigned i) const { return (i+n/3)%4; }
};
inline void Bind(const char* name,unsigned which) { std::printf(" +%u:%s",which,name); }
inline void Unbind(const char* name) { std::printf(" -%s",name); }
inline void Texture(unsigned id,unsigned texture) { std::printf(" %u=%u",id,texture); }
inline void Header(const char* alias,const char* name) { std::printf(" %s/%s",alias,name); }
inline void Close(const char* name) { std::printf(" unload:%s",name); }
inline void Element(unsigned index,unsigned visible,unsigned checked) {
    if (!index) std::printf(" ");
    std::printf("%u",visible+2*checked);
}
template<class Test> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    unsigned limit=argc>1?unsigned(std::atoi(argv[1])):512;
    for (unsigned n=0;n<limit;++n) {
        std::printf("%u",n);
        Test(Trial{n}).Run();
        std::puts("");
    }
    return 0;
}
} // namespace constructscene
