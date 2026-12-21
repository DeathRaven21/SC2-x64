#include "unit_runtime.h"
#include "script_task.h"
#include "entity_catch.h"
#include "build_occupancy.h"
#include "../ballistic_fixture.h"
#include <vector>

namespace ballistic {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static bool prevent;
static void __thiscall Kill(U e,U instigator,const char* reason,float damage) {
    Check(!instigator);Death(reason,damage);
    Byte(e+0x185)=!prevent;
}
struct Original {
    script32::State vm;
    occupancy::Spatial space;
    U sim[0xb70/4]{},s=P(sim);
    std::vector<U> indexes=std::vector<U>(5*0x28080/4);
    U layers[2]{5,P(indexes.data())},planner=P(layers),stats[16]{Bits(.75f)};
    Original() {
        Check(!vm.Run(script));
        for (U i=0;i<5;++i) Call(0xb58b20,{0,layers[1]+i*0x28080});
        Word(s+0x8d0)=P(space.map);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x930)=P(&planner);Word(s+0x928)=space.Object();
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
    }
    void Run(const Trial& t) {
        prevent=t.prevent;
        space.Begin(t);
        space.map[4]=t.outside ? 4:dim;space.map[5]=dim;
        space.Fill(0,{0,0,dim,dim},t.blocked);
        space.Fill(1,{0,0,dim,dim},t.blocked);
        float physics[]{t.gravity.x,t.gravity.y,t.gravity.z,.988f,0};
        Word(s+0xab8)=P(physics);
        unit32::Unit unit;
        U u=unit.Obj(),agent[0xf8/4]{},a=P(agent),motion[0x200/4]{u},m=P(motion),body[24]{};
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        scripttask32::Attach(vm,u+8,"actor");
        Word(u+0x1ac)=s;Word(u+0x19c)=P(space.bp);
        Byte(u+0x18d)=t.dead;Byte(u+0x18f)=t.alt;
        Word(u+0x154)=t.layer;Word(u+0x358)=t.movement;
        std::memcpy(&Word(u+0xa0),&t.pose,28);
        std::memcpy(&Word(u+0xcc),&t.previous,12);Word(u+0xd8)=Bits(1);
        Word(u+0x2ac)=P(body);
        Call(0x785b60,{P(body),P(t.params)},{P(physics)});
        Call(0x785cd0,{0,0,0,0,0,P(&t.pose)},{P(body)});
        std::memcpy(body+18,&t.bodyVelocity,12);
        if (t.agent) {
            Byte(a+0xa0)=1;Word(a+8)=P(stats);
            Call(0xb58af0,{a+0xb4});Word(a+0xd0)=a;
            Call(0xb41a00,{Call(0x798950,{t.layer})&255,0,0,0,a},{planner});
            Word(u+0x768)=a;
        }
        Word(u+0x758)=m;
        Word(m+0x78)=2;
        std::memcpy(&Word(m+0x108),&t.angular,12);
        std::memcpy(&Word(m+0x30),&t.velocity,12);
        std::memcpy(&Word(m+0x3c),&t.previous,12);
        std::memcpy(&Word(m+0x1d8),&t.impulse,12);
        Word(m+0x1e4)=Bits(t.gravityOverride);
        Pose next=t.pose;
        float dt=1;
        Call(t.layer==16 ? 0x7bad60:0x7bf110,{},{m,P(&next),P(&dt)});
        Dump(&dt,1);Dump(&next,7);
        Dump(body+11,13);
        Dump(&Word(m+0x30),6);Dump(&Word(m+0x108),3);Dump(&Word(m+0x1d8),3);
        std::printf(" %u %u %u",Word(m+0x78),Word(u+0x154),Byte(u+0x18d));
        Call(0x7b3960,{0,0,0,0,0,P(&next)},{m,Bits(dt)});
        Call(0x75e9d0,{},{u+8});
        for (U j=1;j<=12 && Word(m+0x78)==2;++j) {
            Word(s+0x920)=j;
            Check(Call(0x7b4260,{m})==1);
            Call(0x75e9d0,{},{u+8});
            std::putchar('|');
            Dump(&Word(u+0xa0),7);Dump(&Word(u+0xd8),1);
            Dump(&Word(m+0x30),3);
            std::printf(" %u %u",Word(m+0x78),Word(u+0x154));
        }
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        if (t.agent) {
            Dump(&Word(a+12),3);Dump(reinterpret_cast<void*>(a+0x19),1);
            if (Word(a+0xd4)) {
                std::printf(" N%u",(Word(a+0xd4)-layers[1])/0x28080);
                Call(0xb41a90,{0,0,0,0,a});
            }
        }
        Check(!vm.Top());
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf(" [%s]",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Check(!vm.Run("result=''"));
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace ballistic
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x14507c4,0x7bfe54,0x7bfe1c,-24);
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220}) Call(f);
    HookJump(0x79aa90,reinterpret_cast<void*>(ballistic::Kill));
    int result=ballistic::Cases<ballistic::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
