#include "projectile_world.h"
#include "../projtrack_fixture.h"

namespace projlaunch {
struct Original : OriginalWorld {
    U state[0x3d8/4]{},e=P(state);
    Original() {
        blueprint32::Run(vm,callbacks);
        Call(0x4fb060,{},{e});
        Word(e)=0x13747f4;
        Word(e+0x1a4)=sim;
        scripttask32::Attach(vm,e,"projectile");
        Word(e+0x390)=bp;
    }
    ~Original() { Call(0x4fb400,{},{e}); }
    void Step(const Sample& s) {
        Configure(s);
        Guidance v(s);
        float out[4]{1,0,0,0};
        Call(0x789930,{0,P(v.axis)},{P(out),Bits(v.rate*.0017453292f)});
        Poses(out,4);
        for (U f:{0x78fe30,0x78ff60}) {
            Call(f,{0,P(v.axis),P(v.spin)},{P(out)});
            Poses(out,3);
        }
        auto Put=[&](U off,const float* src) {std::memcpy(reinterpret_cast<void*>(e+off),src,12);};
        Put(0x318,v.spin);Put(0x324,s.gravity);Put(0x2f4,s.prev);Put(0x3c0,v.goal);
        Word(e+0x3b4)=v.kind;
        Word(e+0x3b8)=v.kind==1?target.Obj()+4:0;
        Word(e+0x3cc)=U(-1);
        std::memcpy(reinterpret_cast<void*>(target.Obj()+0xa8),v.goal,12);
        std::memcpy(reinterpret_cast<void*>(target.Obj()+0xc4),s.prev,12);
        Word(e+0x348)=Bits(v.max);Word(e+0x34c)=Bits(v.rate);
        Word(e+0x35c)=v.next;
        Word(e+0x394)=Bits(v.alternate?-1.f:v.extent);
        Word(e+0x398)=Bits(v.alternate?-1.f:v.seconds);
        Word(bp+0x25c)=Bits(v.extent);Word(bp+0x260)=Bits(v.seconds);
        Word(e+0x3a8)=U(v.underwater)<<8|U(v.lead)<<16;
        Word(e+0x3ac)=U(v.stay)|U(v.tracking)<<16|U(v.ground)<<24;
        Word(e+0x3b0)=U(v.align);
        blueprint32::Run(vm,"result=''");
        Call(0x78b650,{},{e,P(v.pose)});
        Poses(v.pose,7);Poses(state+0x318/4,6);Poses(state+0x2f4/4,3);
        Show(Word(e+0x35c));Show((Word(e+0x3ac)>>16)&255);Show(stream[624]);
        std::printf(" [%s]",blueprint32::Result(vm).c_str());
    }
};
} // namespace projlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    entityclass::Prepare(true);
    Call(0x10671e0);
    int rc=projlaunch::Cases<projlaunch::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}