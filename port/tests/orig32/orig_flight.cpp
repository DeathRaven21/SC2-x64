#include "unit_runtime.h"
#include "script_task.h"
#include "../flight_fixture.h"

namespace flight {
using bvser32::Word;
struct Rules {
    U vt=P(f),f[51]{},category[8]{},bits=0;
    static U __thiscall Lookup(Rules* self,const char* key) {
        Check(!std::strcmp(key,"TARGETCHASER"));Show(123);
        return P(self->category);
    }
    Rules() {
        f[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Transport {
    U vt=P(f),f[5]{};
    unit32::Unit cargo;
    bool loaded=false;
    static U __thiscall Cargo(Transport* self,U dest,bool all) {
        Check(!all);Show(234);
        Word(dest)=Word(dest+4)=dest;
        Word(dest+8)=Word(dest+20)=dest+24;
        Word(dest+12)=dest+24+4*U(self->loaded);Word(dest+16)=dest+40;
        Word(dest+24)=self->cargo.Entity();
        return dest;
    }
    Transport() { f[4]=P(reinterpret_cast<void*>(Cargo)); }
};
struct Original {
    Rules rules;
    Transport transport;
    U sim[0xb70/4]{},s=P(sim);
    U bp[0x950/4]{0x135aef0},b=P(bp);
    Original() {
        Word(0x18df6c0)=0x7f800000;Word(0x18ca52c)=s;
        Word(s+0x8cc)=P(&rules);Word(b+0x5c)=9;
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Test(const Trial& t) {
        rules.bits=t.chaser?1u<<9:0;
        unit32::Unit unit;
        U u=unit.Obj(),motion[0x200/4]{u},m=P(motion);
        Word(s+0xab8)=P(&t.gravity);
        Word(u+0x1ac)=s;Word(u+0x19c)=b;
        transport.loaded=t.loaded;
        if (t.hasTransport) Word(u+0x864)=P(&transport);
        if (t.busy) Word(u+0x318)=1u<<8;
        Word(u+0x6c4)=Bits(t.height);Word(u+0x8a0)=Bits(t.top);
        Word(b+0x35c)=Bits(t.hover);
        Word(b+0x314)=Bits(t.move);Word(b+0x318)=Bits(t.damping);Word(b+0x33c)=Bits(t.lift);
        Word(b+0x2d4)=t.forward;Word(b+0x2e0)=Bits(t.bank);
        Word(b+0x738)=Bits(t.elevation);
        Word(m+0x50)=Bits(t.requested);Word(m+0x4c)=Bits(t.surface);Word(m+0x48)=Bits(t.altitude);
        Word(m+0x5c)=Bits(t.landing);Word(m+0x88)=t.approach;Word(m+0x9c)=Bits(t.offset);
        std::memcpy(motion+0xb4/4,&t.prior,12);
        Show(Call(0x7b6a30,{m})&255);Show(Call(0x7b6ab0,{0,m})&255);
        Show(CallSSE(0x7b6af0,{0,0,0,0,m}));
        Show(CallSSE(0x7b6b40,{0,0,0,0,m},{Bits(t.limit),Bits(t.scale)}));
        Show(CallSSE(0x7b6bf0,{0,0,0,0,0,m},{P(&t.velocity)}));
        U body[24]{},out[12]{};
        std::memcpy(body+0x38/4,&t.rotation,16);
        std::memcpy(body+0x48/4,&t.velocity,12);
        Call(0x7b8720,{0,0,0,0,m},{P(body),P(&t.direction),P(out)});
        for (U i=0;i<9;++i) Show(out[i]);
        U agent[0xf8/4]{};
        agent[0x88/4]=Bits(t.delta.x);agent[0x8c/4]=Bits(t.delta.z);
        if (t.agent) Word(u+0x768)=P(agent);
        if (t.guard) Word(u+0x318)|=1u<<4;
        if (t.attack) Word(u+0x31c)|=1u<<10;
        if (t.descending) Word(u+0x318)|=1u<<10;
        std::memcpy(&Word(u+0xa0),&t.rotation,16);
        Word(b+0x350)=Bits(t.start);Word(b+0x360)=Bits(t.turn);
        Word(b+0x30c)=Bits(t.combat);Word(b+0x358)=Bits(t.tight);
        Word(m+0xa0)=t.mode;
        auto velocity=t.velocity;
        float gain=t.gain;
        Call(0x7b78f0,{P(&t.facing),m},{P(&t.difference),P(&t.direction),P(&t.arrival),
                                      P(out),P(&velocity),P(&gain)});
        for (U i=3;i<9;++i) Show(out[i]);
        Show(Bits(velocity.x));Show(Bits(velocity.y));Show(Bits(velocity.z));
        Show(Bits(gain));
    }
};
} // namespace flight
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x107a830);
    return flight::Run<flight::Original>(argc,argv);
}
