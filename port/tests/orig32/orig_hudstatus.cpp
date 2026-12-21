#include "orig32.h"
#include "../hudstatus_fixture.h"
#include <cstdarg>
#include <string>

namespace hudstatus {
static const char* names[]={"label_clock","label_energy_val","label_mass_val","label_energy_rate",
                            "label_mass_rate","label_unitcap_val","label_research_val","sb_research_bar"};
struct Widget { U a[64]{}; std::string label; };
static Widget widgets[8];
static bool refresh;
static int __cdecl Format(char* dest,size_t count,const char* fmt,va_list args) {
    return _vsnprintf(dest,count,fmt,args);
}
static void __stdcall Assign(Widget* w,U* str,U,U) {
    w->label.assign(str[6]<16?reinterpret_cast<const char*>(str+1):
                    reinterpret_cast<const char*>(str[1]),str[5]);
}
static double __cdecl Elapsed() { return refresh?1.:.5; }
static std::uint64_t __cdecl Tick() { return 10003; }
static U __cdecl ColorLookup() { return full; }
static U& Word(U p) {return *reinterpret_cast<U*>(p);}

// Run the game's HUD callback with a local player snapshot and the PC
// controls installed. Text rasterization and timer services are recorded
// at their boundaries. The optional moving secondary viewport is inactive.
struct Player {
    U snapshot[320]{},army[168]{},entries[8]{},scene[16]{},armies[1]{};
    Player() {
        HookJump(0xf21edc,reinterpret_cast<void*>(Format));
        HookJump(0x4cfbb0,reinterpret_cast<void*>(Elapsed));
        HookJump(0xb81330,reinterpret_cast<void*>(Tick));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Assign));
        HookJump(0xb27c40,reinterpret_cast<void*>(ColorLookup));
        for (int i=0;i<8;++i) {
            auto* a=widgets[i].a;
            entries[i]=P(a);
            a[27]=std::strlen(names[i]); a[28]=15;
            if (a[27]<16) std::memcpy(a+23,names[i],a[27]+1);
            else { a[23]=P(names[i]);a[28]=a[27]; }
            a[0xe8/4]=~0u;
        }
        scene[2]=P(entries); scene[3]=P(entries+8);
        Word(0x18f3d98)=P(scene);
        Word(0x18f3dac)=0;
        Word(0x18f3dd4)=P(widgets+1);
        Word(0x18f3de8)=P(widgets+2);
        Word(0x18f3de4)=P(widgets+5);
        Word(0x18ca63c)=P(snapshot);
        armies[0]=P(army);
        snapshot[0x408/4]=P(armies);
        widgets[7].a[0x84/4]=1;
    }
    void Update(const Frame& f) {
        refresh=f.refresh;
        snapshot[0x474/4]=f.tick;
        snapshot[0x47c/4]=Bits(f.fraction);
        snapshot[0x4c0/4]=f.observer?~0u:0;
        army[0x98/4]=Bits(f.energy);
        army[0x9c/4]=Bits(f.mass);
        army[0xa0/4]=Bits(f.research);
        army[0xa4/4]=Bits(f.energyRate);
        army[0xa8/4]=Bits(f.massRate);
        army[0x204/4]=Bits(f.cap);
        army[0x208/4]=Bits(f.used);
        Call(0xbe3fa0);
    }
    const char* Text(int i) { return widgets[i].label.c_str(); }
    U Color(int i) { return widgets[i].a[0xe8/4]; }
    U Bar() { return widgets[7].a[0xa4/4]; }
};
} // namespace hudstatus
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return hudstatus::Run<hudstatus::Player>(argc>1?std::atoi(argv[1]):4096);
}
