#pragma once
#include "float_fixture.h"
#include <cstring>
#include <string>
#include <vector>

namespace vendorcostume {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline constexpr U limit=7;
inline constexpr const char* setNames[]{"Red\\Armor","BLUE","Red\\Armor","blue","empty","Absent_Set_ID_Long"};
inline constexpr const char* summary=R"(
local o=issued
result=o.Layer..'/'..tostring(o.ClearLayer)..'/'..tostring(o.Apply)..'/'..table.concat(o.CostumeSets,',')
)";
inline int Item(const char* id) {
    std::printf("I%s;",id);
    const char* lookup[]{"red/item","item_blue","alias","case","empty","long_missing_item_id"};
    for (int i=0;i<6;++i) if (!std::strcmp(lookup[i],id)) return i;
    return -1;
}
inline int Set(const char* name) {
    std::printf("S%s;",name);
    if (!std::strcmp(name,"red/armor")) return 0;
    if (!std::strcmp(name,"blue")) return 1;
    if (!std::strcmp(name,"empty")) return 2;
    return -1;
}
inline U BitsFor(const char* name) {
    std::printf("C%s;",name);
    return !std::strcmp(name,"RED") ? 0x55u:!std::strcmp(name,"BLUE") ? 0x66u:0x12u;
}
struct Trial {
    U i;
    std::vector<std::string> items;
    explicit Trial(U index):i(index) {
        const char* names[]{"RED\\Item","ITEM_Blue","Alias","Case","Empty",
                            "Long_Missing_Item_ID","Unknown","RED/item"};
        for (U j=0;j<(i/8)%10;++j) items.emplace_back(names[(i+j*3)%8]);
    }
    U Count() const { return i%8; }
    U Id(U j) const { return (i<<8)+j+3; }
    bool Costumes(U j) const { return ((i>>3)+j)%5!=0; }
    bool Queue(U j) const { return (i/7)%9 && (j+i/5)%4!=3; }
};
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial data(i);
        Driver d;
        d.Play(data);
        std::putchar('\n');
    }
    return 0;
}
} // namespace vendorcostume
