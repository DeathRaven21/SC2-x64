#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

namespace hudidle {
using U=std::uint32_t;
constexpr U Count=19,Units=17;
constexpr const char* names[Count]={
    "idlecount_eng","btn_eng","icon_eng","idlecount_land","btn_land","icon_land",
    "idlecount_air","btn_air","icon_air","idlecount_sea","btn_sea","icon_sea",
    "idlecount_special","btn_special","icon_special","g_acu","btn_acu","icon_acu","idle_acu"
};
constexpr const char* records=R"(
RegisterUnitBlueprint{BlueprintId='a',Categories={'COMMAND'}}
RegisterUnitBlueprint{BlueprintId='b',Categories={'ENGINEER'}}
RegisterUnitBlueprint{BlueprintId='c',Categories={'FACTORY','LAND'}}
RegisterUnitBlueprint{BlueprintId='d',Categories={'FACTORY','AIR'}}
RegisterUnitBlueprint{BlueprintId='e',Categories={'FACTORY','NAVAL'}}
RegisterUnitBlueprint{BlueprintId='f',Categories={'FACTORY','LAND','EXPERIMENTALFACTORY'}}
RegisterUnitBlueprint{BlueprintId='g',Categories={'FACTORY','AIR','NAVAL'}}
RegisterUnitBlueprint{BlueprintId='h',Categories={'FACTORY','LAND','AIR'}}
RegisterUnitBlueprint{BlueprintId='i',Categories={'FACTORY'}}
)";
inline void Check(bool value) { if (!value) std::abort(); }
struct Trial {
    U n;
    bool Controller() const { return n%23==3; }
    bool Hidden() const { return n%11==2; }
    bool Visible() const { return n%4<2; }
    bool Active() const { return n%2; }
    bool Missing() const { return n%31==4; }
    bool Observer() const { return n%33==12; }
    bool Attach() const { return n%3==1; }
    bool Blocked(unsigned frame) const { return (n+frame)%7==5; }
    bool Commander() const { return n%9!=3; }
    bool Dead() const { return n%7==2; }
    bool Busy() const { return n%5==3; }
    bool Idle() const { return n%4!=1; }
    bool Engineer(U i) const { return (i==1 && n%8!=5) || (i==0 && n%4==3) || (i>8 && n%7==5); }
    bool Factory(U i) const { return i>1 && n%19!=3 && (n+i)%6 && ((n+3*i)%10 || i==2); }
    U Ordinal(U i) const { return i<=1?i:2+(i-2)%7; }
    U Faction(U frame) const { return n%19==2?3:(n+frame)%3; }
};
template<class API> void Exercise(API& api,Trial trial) {
    std::printf("%u ",trial.n);
    api.Start();
    for (U frame=0;frame<2;++frame) {
        api.Update(frame);
        if (frame==1 && trial.n%4==0) api.Expire();
        if (!trial.Controller() && !trial.Missing() && !trial.Observer()) {
            for (U slot=0;slot<6;++slot) {
                U k=(trial.n+frame*3+slot)%6;
                if (api.Enabled(k)) for (U j=0;j<1+(trial.n+k)%5;++j) api.Click(k);
            }
        }
    }
    api.Shutdown();
    std::puts("");
}
inline void Image(const std::string& path) {
    if (!path.empty()) Check(path.find("/textures/ui/common/icons/hud/units/")==0);
    std::printf("%s ",path.substr(path.find_last_of('/')+1).c_str());
}
} // namespace hudidle
