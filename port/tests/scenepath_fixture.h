#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace scenepath {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
struct Case {
    U i;
    bool Controller() const { return i%3!=1; }
    U Width() const {
        constexpr U w[]={0,640,1279,1280,1281,1920,~0u};
        return w[(i/3)%7];
    }
    U Height() const {
        constexpr U h[]={0,480,719,720,721,1080,~0u};
        return h[(i/21)%7];
    }
    bool Exists(const char* name) const {
        std::printf(" exists[%s]",name);
        return i%2;
    }
    std::string Name() const {
        switch (i%8) {
        case 0: return "frontend_matchmaking";
        case 1: return "";
        case 2: return "Ui_Dialog";
        case 3: return "menu name";
        case 4: return std::string("menu\0argument",13);
        case 5: return std::string(238,'x');
        case 6: return "button%s%03d";
        default: return "skirmish_menu";
        }
    }
};
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Probe h;
    for (U i=0;i<count;++i) {
        Case t{i};
        auto suffix=i%5==2?h.WindowSuffix():i%5==3?std::string(".extra"):std::string();
        std::printf("%u",i);
        auto file=h.Make(t,t.Name().c_str(),suffix.c_str());
        std::printf(" path[%s]\n",file.c_str());
    }
    return 0;
}
} // namespace scenepath