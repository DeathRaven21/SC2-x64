#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace commandpreview {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr const char* script=R"lua(
function LOC(x) return 'translated/'..x end
orders={
 RULEUCC_Move={name='move'}, RULEUCC_Stop={name=''}, RULEUCC_Attack={},
 RULEUCC_SiloBuildAntiNuke={name='defense'}, RULEUCC_SiloBuildRedirectNuke={name='redirect'},
 RULEUCC_SiloBuildNuke={name='offense'}, RULEUCC_SiloBuildEMP={name='electromagnetic pulse'},
 controller_base_id={name='<LOC ability_234>test ability'}
}
)lua";
struct Trial {
    U i;
    U Cap() const {
        constexpr U ids[]={0x10000,0x4000,0x20000,0x8000,1,2,4,5,0x4000000,0x80000000,0x40,
                           0x4000,0x10000,0x20000,0x8000,0x4000000,0x4000000};
        return ids[i%17];
    }
    U Units() const { constexpr U n[]={1,1,1,2,1,0,1};return n[i/17%7]; }
    bool Owner() const { return i%13!=5; }
    bool Ability() const { return i%5!=2; }
    bool Visible() const { return (i&4)!=0; }
    U Weapons() const { return i/23%4==1 ? i%3 : 2; }
    const char* Id() const { return i%2?"Ability\\Long_Ability_ID":"HUNKER"; }
    int Stock(int group,int pool) const {
        if (group==2) return pool==1 ? 5:4;
        return int((i/(group?31:7)+pool*group)%4);
    }
    float Funds(int type) const {
        constexpr float values[]={100,20,0,19.999f,50,9,49.999f,10,60,59.999f};
        return values[(i/(type?11:5))%10];
    }
    static float Cost(int weapon,int type) {
        return weapon?(type?10.f:60.f):(type?20.f:50.f);
    }
};
inline void Sound(const char* s) { std::printf(" cue[%s]",s); }
inline void Lookup(const char* s) { std::printf(" lookup[%s]",s); }
inline void Report(bool visible,const std::string& caption) {
    std::printf(" %d [%s]\n",int(visible),caption.c_str());
}
template<class Host> int Run(int argc,char** argv) {
    Host h;
    U count=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        h.Test({i});
    }
    return 0;
}
} // namespace commandpreview
