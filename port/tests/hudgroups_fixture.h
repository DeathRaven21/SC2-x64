#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace hudgroups {
using U=std::uint32_t;
constexpr const char* action="GroupsJoystickButtonHandler";
constexpr const char* names[]{"l_abils","label_abil_name","l_up_flash","l_rt_flash","l_dn_flash","old_flash_child","other"};
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Mark(char tag,U value=0) { std::printf("%c%u ",tag,value); }
inline void Text(const char* value) { std::printf("<%s> ",value); }
inline std::string Localize(const char* table,const char* key) {
    return std::string(table)+"/"+key;
}
struct Trial {
    U n;
    bool Pad() const { return n%11!=0; }
    bool Extra() const { return n%5==0; }
    bool Hidden() const { return n%7==1; }
    bool Visible() const { return n&1; }
    bool Active() const { return n&2; }
    bool Present(U i) const { return (n+7*i)%13!=0; }
    U Mask() const { return n/5%8; }
    U Button(U j) const {
        const U btn[]{8,9,11,10,7,8,8,11,9,9,11,8};
        return btn[(n+j)%12];
    }
    U Modifiers(U j) const { return ((n*1237+j*251)^0x42)&0x7ff; }
};
inline void State(bool open,bool first,U mask,bool input,U visible) {
    std::printf("[%u%u %u %u %u] ",U(open),U(first),mask,U(input),visible);
}
template<class T> int Run(int argc,char** argv) {
    T fixture;
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        Trial t{U(i)};
        std::printf("%d ",i);
        fixture.Begin(t);
        fixture.Show(true);
        fixture.Inspect();
        if (t.Pad()) {
            fixture.Seed(t.Mask());
            for (U j=0;j<7;++j) {
                auto button=t.Button(j),mods=t.Modifiers(j);
                fixture.Press(13,button,mods);
                fixture.Inspect();
                fixture.Press(j==4?14:16,button,mods);
                fixture.Inspect();
            }
            fixture.Show(true);
            fixture.Clear();
            fixture.Clear();
        }
        fixture.Show(false);
        fixture.Inspect();
        fixture.End();
        std::puts("");
    }
    return 0;
}
} // namespace hudgroups
