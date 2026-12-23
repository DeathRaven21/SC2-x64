#pragma once
#include "mainmenu_fixture.h"
#include "float_fixture.h"
#include <direct.h>
#include <process.h>
#include <vector>

namespace mpactivate {
using mainmenu::U;
using mainmenu::Check;
constexpr const char* names[]{"label_title","label_mapname","map_image","op_image",
                             "g_allsummary","a","p1_selected","p2_selected",
                             "p3_selected","p4_selected","label_matchtime"};
constexpr const char* locale="function LOC(text) return 'localized '..text end";
struct Scripts {
    std::string directory="tmp_mpactivate_"+std::to_string(_getpid());
    std::vector<std::string> paths;
    Scripts() {
        Check(!_mkdir(directory.c_str()));
        auto save=[&](const char* file,const char* text) {
            auto& path=paths.emplace_back(directory+"/"+file);
            auto* out=std::fopen(path.c_str(),"wb");
            Check(out && std::fputs(text,out)>=0 && !std::fclose(out));
        };
        save("dataInit.lua","defaultName='a rather long scenario name'");
        save("first.lua","ScenarioInfo={name=defaultName,x360_name='Pad entry'}");
        save("second_scenario.lua","ScenarioInfo={name='Fallback'}");
        save("empty.lua","ScenarioInfo={name=defaultName,x360_name=''}");
        save("GameColors.lua","GameColors={FactionColors={{{ui_flag='green'}}}}");
    }
    ~Scripts() {
        for (auto& path:paths) Check(!std::remove(path.c_str()));
        Check(!_rmdir(directory.c_str()));
    }
};
struct Trial {
    U i;
    bool Pad() const { return i%2!=0; }
    bool Scene() const { return i%23!=4; }
    bool Visible() const { return (i&2)!=0; }
    bool Active() const { return (i&4)!=0; }
    bool Clock() const { return i%9!=3; }
    bool Dialog() const { return (i&8)!=0; }
    bool Paused() const { return (i&16)!=0; }
    bool Focused() const { return i%7!=4; }
    bool HasJoy() const { return (i&32)!=0; }
    U Current() const { return (i>>1)&3; }
    U Players() const { return (i/2)%6; }
    bool Remote(U j) const { return (i+(j<<2))%7<4; }
    bool Observer(U j) const { return (i+j)%5==1; }
    std::string Map() const { return i%3?"Island":"wide_front_test_region"; }
    std::string Script() const {
        return i%3==1?"/maps/first.lua":i%3==2?"/maps/second_scenario.lua":"/maps/empty.lua";
    }
    int Ticks() const {
        static constexpr int values[]{0,5,594,595,600,35994,35995,35999,36000,36005,240000,142777,
                                     1234567,85542591,-47,-2041};
        return values[(i/2)%std::size(values)];
    }
    float Fraction() const { return (i/32)%5*.25f; }
};
inline void Focus(const char* key) { std::printf(" focus:%s",key); }
inline void Write(const char* key,const char* value) { std::printf(" %s[%s]",key,value); }
inline void Show() { std::printf(" show"); }
inline void Hide() { std::printf(" hide"); }
inline void Stop() { std::printf(" vibration"); }
inline void Dialog() { std::printf(" dialog"); }
inline void Hud() { std::printf(" hud"); }
inline void Command(const char* s) { std::printf(" cmd:%s",s); }
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"Summary_Menu"));
    return std::string("text_")+key;
}
inline void State(bool visible,bool scene,bool navigation,bool cursor,U stat,U markers,U flags,bool prompt) {
    std::printf(" v%d/%d nav%d/%d %u/%u/%u/%d",visible,scene,navigation,cursor,stat,markers,flags,prompt);
}
template<class Play>
int Run(int argc,char** argv,Play play) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        play(Trial{i});
        std::puts("");
    }
    return 0;
}
} // namespace mpactivate
