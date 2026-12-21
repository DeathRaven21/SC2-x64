#pragma once
#include "float_fixture.h"
#include <cstring>
#include <string>
#include <vector>

namespace vendorweapon {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
constexpr U units=3,slots=3,limit=units*slots;
inline constexpr const char* labels[]{"Arm","Weapon_Label_With_Long_Name","gun","Arm","absent"};
inline constexpr const char* setup=R"(
result=''
for i=0,8 do
    local id=tostring(i)
    _G['w'..id]={
        OnEnableWeapon=function(self,v) result=result..id..(v and '+' or '-') end
    }
end
)";
inline int Item(const char* id) {
    std::printf("I%s;",id);
    const char* keys[]{"a/b","long_weapon_item_name","c","alias","missing"};
    for (int i=0;i<5;++i) if (!std::strcmp(keys[i],id)) return i;
    return -1;
}
inline int Slot(U owner,U count,const char* label) {
    std::printf("L%u(%s)",owner,label);
    for (U i=0;i<count;++i) if (!std::strcmp(labels[(i+owner)%slots],label)) return int(i);
    return -1;
}
inline void Waiting(U index,bool waiting) { std::printf("%c%u",waiting ? 'D':'E',index); }
inline void State(bool enabled,bool waiting,U pending) {
    std::printf("%u%u%u",U(enabled),U(waiting),pending);
}
struct Trial {
    U i;
    std::vector<std::string> items;
    explicit Trial(U index):i(index) {
        const char* names[]{"A\\B","long_weapon_item_name","C","Alias","Missing","Unknown","A/B"};
        for (U j=0;j<(i/4)%10;++j) items.emplace_back(names[(i/40+j*5)%7]);
    }
    U Count() const { return i%4; }
    U Weapons(U user) const { return 1+(i+user)%slots; }
    bool Manual(U index) const { return (i/3+index)%3==1; }
    bool Enabled(U index) const { return (i>>(index%5))&1; }
    bool Sleeping(U index) const { return ((i/7+index)%2)!=0; }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        d.Play(Trial(i));
        std::putchar('\n');
    }
    return 0;
}
} // namespace vendorweapon
