#pragma once
#include "stretchcursor_fixture.h"

namespace stretchcursor {
constexpr const char* records=R"(
RegisterUnitBlueprint{BlueprintId='mobile',Categories={'MOBILE','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='structure',Categories={'STRUCTURE','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='engineer',Categories={'ENGINEER','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='command',Categories={'COMMAND','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'CARRIER','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='untargetable',Categories={'UNTARGETABLE'}}
RegisterUnitBlueprint{BlueprintId='ferry',Categories={'UNTARGETABLE','FERRYBEACON'}}
RegisterUnitBlueprint{BlueprintId='other',Categories={'UNTARGETABLE','SELECTABLE'}}
)";
struct PaintTrial {
    U i;
    bool Pad() const { return i&1; }
    bool Right() const { return i%13!=0; }
    bool Frame() const { return !Pad() && Mode()==1 && (i&16); }
    U Mode() const { return i%37==0?0:1+((i>>1)&1); }
    U Selected() const { return (i>>2)&3; }
    U Focus() const { return i%23?0:~0u; }
    bool Enemy() const { return i%17!=0; }
    bool Prepaint() const { return i%7==0; }
    unsigned Army(U j) const {
        return (i+3*j)%31==0?2:Mode()==1?U((i+j*7)%5==0):U((i+j*7)%5!=0);
    }
    unsigned Id(U j) const { return (Army(j)<<20)|(j+12); }
    U Category(U j) const { return (i+3*j)%4?((i/5+3*j)%8):0; }
    U Movement(U j) const { return (i/7+j*5)%12; }
    bool Upgrading(U j) const { return (i+3*j)%7==0; }
    bool Attached(U j) const { return j && i%9==0 && !Army(0); }
    bool Dead(U j) const { return (i+j*3)%11==0; }
    bool Blocked(U j) const { return (i+j*3)%13==0; }
    bool Visual(U j) const { return (i+j*5)%9!=0; }
    bool Attack(U id) const { return (i+(id&15))%7!=0; }
    unsigned Layer(U j) const { return (i+j)%5?0x100:0x200; }
    float Distance() const { return float(i%47)*10; }
    float Center() const { return 24.f+float((i/7)%5)*12; }
    float Mouse() const { return 48.f+float((i/13)%5)*8; }
    float X(U j) const { return 28.f+16.f*j; }
};
template<class T> void CameraSetup(T& c) {
    c.SetViewport({0,0},{128,128});
    c.SetOrthographic(128,128,1.f,256.f);
    c.SetLookAt({48,150,24},{48,0,24},{0,0,1});
}
inline void Order(U count,U type,U target,U id,U form,const void* rotScale,bool clear) {
    U bits[5]{};
    std::memcpy(bits,rotScale,sizeof bits);
    std::printf(" o%u.%u.%u.%u.%u.%d",count,type,target,id,form,clear);
    for (U b:bits) std::printf(".%08x",b);
}
inline void Sound(const char* cue) {
    Check(std::strcmp(cue,"SC2/UI/Controller/snd_UI_controler_paint_attack_confirmation")==0);
    std::printf(" sound");
}
inline void EndPaint(U mode,U radius,U paint,U highlights) {
    std::printf(" m%u/%08x/%u/%u",mode,radius,paint,highlights);
}
template<class T,class R> void TestPaint(R rules,unsigned n) {
    worldselect::Data data;
    T t(data,rules);
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        t.Begin(PaintTrial{i});
        t.Step();
        t.Step();
        t.End();
        std::putchar('\n');
    }
}
} // namespace stretchcursor
