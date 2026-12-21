#include "weapon_script.h"
#include "unit_runtime.h"
#include "../unitimpulse_fixture.h"

namespace impulse {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original {
    script32::State vm;
    unit32::Unit actor;
    U u=actor.Obj(),sim[0xb70/4]{},s=P(sim),bp[0x940/4]{},rng[625]{};
    Original() {
        Check(!vm.Run(script));
        Call(0x4fb060,{},{actor.Entity()});unit32::SetupEntity(actor.Entity(),true);
        scripttask32::Attach(vm,actor.Entity(),"actor");
        Word(u+0x1ac)=s;Word(u+0x19c)=P(bp);
        Word(s+0x8dc)=P(vm.wrapper);Word(s+0x924)=P(rng);
    }
    ~Original() { Call(0x4fb400,{},{actor.Entity()}); }
    void Run(const Trial& t) {
        U agent[0xf8/4]{},motion[0x200/4]{u},m=P(motion),body[24]{};
        Call(0x411580,{t.seed,0,P(rng)});
        Byte(P(bp)+0x2d6)=t.canFly;
        Word(u+0x768)=t.agent?P(agent):0;agent[0x28/4]=U(t.status);
        Byte(u+0x18c)=t.building;Byte(u+0x18d)=t.dead;
        Word(u+0x154)=t.mask%18;
        Word(u+0x358)=t.seed%11;
        std::printf("%u ",Call(0x7b3e30,{m})&255);
        Word(u+0x154)=t.layer;Word(u+0x358)=t.movement;
        Word(u+0x8a0)=Bits(t.margin);
        std::memcpy(&Word(u+0xa0),t.pose,28);
        Word(u+0x2ac)=P(body);Call(0x785b60,{P(body),P(t.params)},{0});
        std::memcpy(body+18,&t.body,12);
        Word(u+0x758)=m;Word(m+0x78)=t.state;
        std::memcpy(&Word(m+0x108),&t.spin,12);
        std::memcpy(&Word(m+0x30),&t.velocity,12);
        std::memcpy(&Word(m+0x3c),&t.prior,12);
        std::memcpy(&Word(m+0x1d8),&t.cumulative,12);
        Word(m+0x1e4)=Bits(t.overrideValue);
        Byte(m+0x8d)=!!(t.mask&32);Byte(m+0x8e)=!!(t.mask&64);Byte(m+0x90)=!!(t.mask&128);
        std::memcpy(&Word(m+0xcc),&t.prior,12);
        Call(0x7b3210,{0,0,0,0,m,P(&t.impulse)});
        Print(&Word(m+0xcc),3);
        Call(0x7b3320,{},{m,P(&t.impulse),U(t.ballistic),Bits(t.gravity)});
        Print(body+11,13);Print(&Word(m+0x30),6);Print(&Word(m+0x108),3);Print(&Word(m+0x1d8),4);
        std::printf("%u %u %u %u%u%u ",rng[624],Word(u+0x154),Word(m+0x78),
                    Byte(m+0x8d),Byte(m+0x8e),Byte(m+0x90));
        Check(!vm.Top());
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]\n",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Check(!vm.Run("result=''"));
    }
};
} // namespace impulse
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    int rc=impulse::Cases<impulse::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}