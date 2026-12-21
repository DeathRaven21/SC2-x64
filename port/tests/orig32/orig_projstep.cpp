#include "projectile_sweep.h"
#include "../projstep_fixture.h"

namespace projsweep {
struct Original : OriginalWorld {
    void State() {
        for (U pair:{0x7c,0x2dc,0x300,0x318}) for (U j=0;j<3;++j) Print(Word(p+pair+j*4));
        for (U j=0;j<7;++j) Print(Word(p+0x1ac+j*4));
        Print(Word(p+0x1cc));Print(Word(p+0x354));
        Print(Word(p+0x3a8)>>24);Print((Word(p+0x3ac)>>16)&255);
        Print(Word(p+0x1d0));Print(U(Word(sim+0xae8)==p+0x60));
        Show();
    }
    void Step(const Scene& s) {
        Configure(s);
        Frame v(s);
        Word(sim+0x920)=v.tick;
        Word(p+0x98)=Bits(v.w);Word(p+0x9c)=Bits(v.x);
        Word(p+0xa0)=Bits(v.y);Word(p+0xa4)=Bits(v.z);
        Put(p+0x7c,v.scale);Put(p+0x30c,v.change);
        Put(p+0x318,v.velocity);Put(p+0x2dc,v.pending);
        Put(p+0x2d0,v.gravity);Put(p+0x300,v.spin);
        Word(p+0x330)=Bits(v.damping);Word(p+0x340)=Bits(v.accel);
        Word(p+0x348)=Bits(v.speed);Word(p+0x34c)=Bits(v.rate);
        Word(p+0x350)=v.expiration;Word(p+0x354)=v.prior;Word(p+0x358)=v.limit;
        Word(p+0x3a8)|=U(v.stored)<<24;
        Word(p+0x3ac)=U(v.hold)|U(v.upright)<<8|U(v.track)<<16;
        Word(p+0x3b0)=v.align;
        if (v.track) {
            Word(p+0x3b4)=v.lost?0:2;
            Word(p+0x3b8)=0;
            Put(p+0x3c0,s.other);
            Word(p+0x394)=0;
        }
        Print(Call(0x760290,{0,p+0x34}));
        State();
        if (Word(p+0x334)!=Bits(-1.f)||v.prior!=Word(p+0x354)) {
            std::memcpy(&Word(p+0x98),&Word(p+0x1ac),28);
            ++Word(sim+0x920);
            Print(Call(0x760290,{0,p+0x34}));
            State();
        }
    }
};
} // namespace projsweep
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    projsweep::Prepare();
    int rc=projsweep::Cases<projsweep::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
