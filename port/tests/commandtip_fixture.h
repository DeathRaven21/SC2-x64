#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace commandtip {
using U=std::uint32_t;
enum { Plain,Price,Mass,Energy,Nuke,Defense,Emp,Redirect,Simple,Frame,Rich,Background,Count };
constexpr const char* names[]={"grp_command_ttip","grp_cmd_res_ttip","label_mass_g2","label_energy_g2",
    "label_nuke_g2","label_anti_nuke_g2","label_emp_g2","label_redirect_nuke_g2","label_order_tooltip",
    "img_order_tooltip_bg","label_rsc_tooltip","img_rsc_tooltip_bg"};
constexpr const char* commands[]={"RULEUCC_Attack","RULEUCC_Repair","RULEUCC_Stop","RULEUCC_Move",
    "RULEUCC_Jump","RULEUCC_Teleport","RULEUCC_SiloBuildNuke","RULEUCC_SiloBuildAntiNuke",
    "RULEUCC_SiloBuildEMP","RULEUCC_SiloBuildRedirectNuke","unitcannon_fire","custom_order",""};
constexpr const char* script=R"lua(
function LOC(text) return 'LOC/'..text end
orders={
    RULEUCC_Attack={name='Attack'}, RULEUCC_Repair={name='Repair'}, RULEUCC_Stop={name='Stop'},
    RULEUCC_Move={name='Move'}, RULEUCC_Jump={name='Jump'}, RULEUCC_Teleport={name='Teleport'},
    RULEUCC_SiloBuildNuke={name='Nuclear missile'}, RULEUCC_SiloBuildAntiNuke={name='Anti missile'},
    RULEUCC_SiloBuildEMP={name='EMP'}, RULEUCC_SiloBuildRedirectNuke={name='Redirect'},
    unitcannon_fire={name='Launch'}, custom_order={name=''}
}
keys={RULEUCC_Attack='A',RULEUCC_Repair='R',RULEUCC_Stop='',RULEUCC_Move=false,
    RULEUCC_Jump='Ctrl-J',RULEUCC_Teleport='Ctrl-T',RULEUCC_SiloBuildAntiNuke='CTRL+A',
    test_ability='Alt-Z'}
)lua";
inline int lookups;
inline U Shortage(const char* name) {
    if (std::strcmp(name,"build_need_resources")) std::abort();
    return 0xffbb4320u+(++lookups);
}
struct Trial {
    int i;
    int Mode() const { return i%5; } // 0 fixed, 1 command, 2..4 blueprint
    bool Ability() const { return Mode()>=2; }
    const char* Command() const { return commands[(i/5)%13]; }
    const char* Action() const { return Mode()?"xtra":Command(); }
    const char* Id() const { return i&4?"test_ability":"alternate"; }
    const char* Title() const { return i%11?"Activation":""; }
    const char* ActiveTitle() const { return i%7?"Active version":""; }
    const char* Source() const { return Mode()==3?"mass":Mode()==4?"ENERGY":"none"; }
    bool Active() const { return i&1; }
    bool Toggle() const { return i&2; }
    int Gate() const { return (i/81)%15; }
    int Slot() const { return i%8; }
    int Units() const { return 1+i%4; }
    bool Launcher(int j) const { return ((i/65)>>j)&1; }
    bool Other(int j) const { return ((i/13)>>j)&1; }
    int Stock(int k) const { return (i*3+k*9)%39-3; }
    float Stored(int k) const { return float((i*7+k*23)%70)*.5f; }
    float Cost(int k) const { return float((i*17+k*43)%92)*.25f; }
};
template<class T> int Run(int n) {
    T subject;
    for (int i=0;i<n;++i) {
        lookups=0;
        Trial t{i};
        subject.Apply(t);
        std::printf("%d %d %02x",i,lookups,subject.Flags());
        for (int j=0;j<Count;++j) {
            std::printf(" %d.%d",int(subject.Visible(j)),subject.Order(j));
            if (j==Energy || j==Mass) std::printf("/%08x",subject.Color(j));
            if (j==Simple || j==Rich || (j>=Mass && j<=Redirect)) std::printf(":%s",subject.Text(j));
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace commandtip
