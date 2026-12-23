#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace customscene {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr char script[]=R"(
result=''
local scene={}
function scene.CloseCustomUIScene(id) result=result..':'..id end
function import(path) assert(path=='/lua/ui/game/gamemain.lua') return scene end
)";
struct Trial {
    U bits;
    bool Visible() const { return bits&1; }
    bool Active() const { return bits&2; }
    bool Loaded() const { return !(bits&4); }
    bool Show() const { return bits&8; }
    std::string Calls() const {
        const auto name=(bits&16)?std::to_string(bits):(bits&32)?"'custom_ui_scene_abcdefghijklmnopqrstuvwxyz'":
                        (bits&64)?"'s'":"'mission_2'";
        return (bits&128)?"assert(UILoadCustomScene("+name+",'second')=='second')":
                          "assert(UILoadCustomScene("+name+")==tostring("+name+"))";
    }
};
inline void Opened(const char* alias,const char* name) { std::printf(" load %s %s",alias,name); }
inline void Removed(const char* alias) { std::printf(" remove %s",alias); }
inline void Transition(bool show) { std::printf(show?" show":" hide"); }
inline void State(bool current,bool visible,bool active,const char* alias,U count) {
    std::printf(" state %u%u%u %s %u",current,visible,active,alias,count);
}
template<class Host> int Run(int argc,char** argv) {
    Host driver;
    const int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        std::printf("%d",i);
        driver.Start();
        for (U bits:{U(i),U(i)*13+71,U(i)*231+4}) {
            Trial t{bits};
            driver.Load(t);
            driver.Inspect();
            driver.SetVisible(t.Show());
            driver.Inspect();
            bool handled=driver.Close();
            std::printf(" close %u",handled);
            driver.Inspect();
        }
        driver.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace customscene
