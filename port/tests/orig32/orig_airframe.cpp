#include "unit_runtime.h"
#include "weapon_script.h"
#include "build_occupancy.h"
#include "../airframe_fixture.h"
#include <vector>

namespace airframe {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U __thiscall Value(U p) { return p+4; }
struct Rules {
    U vt=P(f),f[51]{},category[8]{},empty[8]{},bits=0;
    static U __thiscall Lookup(Rules* self,const char* key) {
        if (!std::strcmp(key,"TARGETCHASER")) return P(self->empty);
        Check(!std::strcmp(key,"TRANSPORTATION"));
        return P(self->category);
    }
    Rules() {
        f[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    script32::State vm;
    occupancy::Spatial space;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),army[0x360/4]{0x137c9bc},rng[628]{};
    U bp[0x950/4]{0x135aef0},b=P(bp);
    std::vector<U> indexes=std::vector<U>(5*0x28080/4);
    U layers[2]{5,P(indexes.data())},planner=P(layers),stats[16]{Bits(.75f)};
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    std::uint8_t cells[16*16]{};
    U grid[4]{16|(16<<16),0,0,P(cells)},ptr=P(grid),ref=P(&ptr);
    U grids[5]{0,0,0,P(&ref),P(&ref)+4},owner=P(grids);
    U spec[0x3c0/4]{},gun=P(spec);
    Original() {
        Check(!vm.Run(script));
        for (U i=0;i<5;++i) Call(0xb58b20,{0,layers[1]+i*0x28080});
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x924)=P(rng);
        Word(s+0x8d0)=P(space.map);Word(s+0x8dc)=P(vm.wrapper);
        Word(s+0x930)=P(&planner);Word(s+0x928)=space.Object();
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values)+4;Word(0x18df6ec+12)=0;
        Word(b+0xb0)=Word(b+0xb4)=Word(b+0xb8)=Bits(1);
        Word(b+0x7b4)=2;
        Word(s+0x92c)=P(&owner);Byte(0x18ca50d)=0;
        Call(0x5aa410,{0,0,0,0,gun+0x288});
        Word(gun+0x84)=6;Word(gun+0xc8)=Bits(180);
        auto air=b+0x2d4;
        Byte(air+2)=1;Word(air+12)=Bits(.625f);
        Word(air+0x38)=Word(air+0x84)=Bits(1);
        for (U j=0;j<8;++j) Word(air+0x40+4*j)=Bits(j<4?1:3);
    }
    ~Original() { Call(0x5a7c20,{gun+0x288});Word(0x18ca52c)=0; }
    void Test(const Sample& t) {
        Call(0x411580,{t.seed,0,P(rng)});rules.bits=t.transport;var[1]=Bits(t.look);
        space.Begin(t);
        space.map[4]=space.map[5]=placement::dim;
        std::memcpy(&Word(b+0xdc),&t.primary,16);std::memcpy(&Word(b+0xec),&t.alternate,16);
        Word(b+0x738)=Bits(t.elevation);Word(b+0x7a0)=Bits(.1f);Word(b+0x7a4)=Bits(t.rate);
        U air=b+0x2d4;
        Byte(air+7)=t.wing;Word(air+0x7c)=Bits(t.start);
        Word(air+0x68)=Bits(t.lift);Word(air+0x60)=Bits(t.cap);Word(air+0x8c)=Bits(t.rate);
        Word(air+0x88)=Bits(t.hover?.75f:0);
        std::memset(cells,t.blockedSite?255:1,sizeof(cells));
        if (t.index%3==1) cells[5*16+6]=1;
        Word(air+8)=Bits(t.automatic?.15f:0);
        Word(air+0x10)=Bits(1.75f);Word(air+0x14)=Bits(4);
        Word(air+0x64)=Bits(t.cap*.25f);Word(air+0x70)=Bits(1.2f);
        Word(air+0x74)=Bits(3);Word(air+0x78)=Bits(6);Word(air+0x80)=Bits(.25f);
        Word(b+0x724)=Bits(1.5f);
        float physics[]{t.gravity.x,t.gravity.y,t.gravity.z,.988f,0};
        Word(s+0xab8)=P(physics);
        unit32::Unit unit;
        U u=unit.Obj(),agent[0xf8/4]{},a=P(agent),motion[0x200/4]{u},m=P(motion),body[24]{};
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        scripttask32::Attach(vm,u+8,"actor");
        Word(u+0x1ac)=s;Word(u+0x19c)=b;Word(u+0x1b0)=P(army);
        Byte(u+0x18d)=t.dead;Word(u+0x154)=t.layer;Word(u+0x358)=2;
        Word(u+0x318)=t.hover?1<<8:0;
        weaponunit32::Weapon weapon;
        U w=weapon.Obj(),slots[1]{w},attacker[0xb0/4]{0x1367f84},owner=P(attacker);
        if (t.armed) {
            Word(u+0x848)=owner;Word(owner+0x40)=u;
            Word(owner+0x90)=P(slots);Word(owner+0x94)=P(slots+1);
            Word(owner+0x68)=2;Word(owner+0x80)=~0u;
            std::memcpy(&Word(owner+0x74),&t.point,12);
            Word(w+0x44)=s;Word(w+0x48)=gun;Word(w+0x50)=owner;
            Word(w+0x54)=u;Word(w+0x98)=~0u;Word(w+0xd0)=Bits(1);
            Word(w+0x7c)=t.restricted?0:127;Byte(w+0x10f)=Byte(w+0x10c)=1;
            Word(w+0xc4)=Bits(20);Word(w+0xcc)=Bits(400);
        }
        Word(u+0x6dc)=Word(u+0x6e0)=Bits(1);
        Word(u+0x8a0)=Bits(t.cap);
        Word(u+0x6c4)=Bits(t.elevation);Word(u+0x6c8)=Bits(1.15f);
        Word(u+0x6d0)=Word(u+0x6d4)=Word(u+0x6d8)=Bits(1);
        std::memcpy(&Word(u+0xa0),&t.pose,28);
        std::memcpy(&Word(u+0xcc),&t.previous,12);Word(u+0xd8)=Bits(1);
        Word(u+0x2ac)=P(body);
        Call(0x785b60,{P(body),P(t.params)},{P(physics)});
        std::memcpy(body+18,&t.bodyVelocity,12);std::memcpy(body+21,&t.angular,12);
        U group[0xb0/4]{},handle=P(group),slot[16]{};
        if (t.formation) {
            group[2]=1<<16;group[0x4c/4]=t.index&1;
            group[0x84/4]=P(slot);
            slot[7]=Bits(t.goal.x+2);slot[8]=Bits(t.goal.z-1);
            slot[9]=Bits(t.goal.x-.25f);slot[10]=Bits(t.goal.z+1.25f);
            slot[13]=1<<8;
            Word(a+0x44)=P(&handle);
        }
        Byte(a+0xa0)=1;Word(a+8)=P(stats);Byte(a+0x54)=t.through;
        Word(a+0x28)=t.index%10==1?3:0;
        Word(a+0x34)=Bits(t.heading);Word(a+12)=Bits(t.pose.p.x);Word(a+16)=Bits(t.pose.p.z);
        Word(a+0x88)=Bits(t.drift.x);Word(a+0x8c)=Bits(t.drift.z);Byte(a+0x21)=1;
        Call(0xb58af0,{a+0xb4});Word(a+0xd0)=a;
        Call(0xb41a00,{Call(0x798950,{t.layer})&255,0,0,0,a},{planner});
        Word(u+0x768)=a;Word(u+0x758)=m;
        std::memcpy(&Word(m+0x30),&t.velocity,12);std::memcpy(&Word(m+0x3c),&t.previous,12);
        std::memcpy(&Word(m+0x18),&t.goal,12);std::memcpy(&Word(m+0x24),&t.direction,12);
        Word(m+0x74)=t.target;Word(m+0xa0)=t.mode;
        Word(m+0x4c)=Bits(2);Word(m+0x5c)=Bits(t.landing);Word(m+0x9c)=Bits(t.offset);
        Word(m+0x80)=t.vertical;Word(m+0x84)=t.turn;
        Word(m+0x7c)=t.stopped;Word(m+0x88)=t.approach;
        for (U j=0;j<5;++j) {
            Word(s+0x920)=t.tick+j;
            Check(Call(0x7b4260,{m})==1);
            Call(0x75e9d0,{},{u+8});
            Show(Word(u+0x154));Show(Word(u+0x318));
            Show(Word(u+0x31c));Show(Word(m+0xa4));Show(Word(m+0xa8));
            for (U off:{0x78,0x74,0x7c,0x80,0x84,0xa0,0xac}) Show(Word(m+off));
            Show(rng[624]);
            Dump(&Word(u+0xa0),7);Dump(body+11,13);
            Dump(&Word(m+0x18),6);
            for (U off:{0x48,0x4c,0x50}) Show(Word(m+off));
            Dump(&Word(m+0xb4),3);Dump(&Word(m+0xfc),9);
            Dump(&Word(a+12),2);Dump(reinterpret_cast<void*>(a+0x19),1);Dump(&Word(a+0x2c),3);
            std::putchar('|');
            if (Word(m+0x78)==2) break;
        }
        Word(s+0xae8)=Word(s+0xaec)=s+0xae8;
        if (Word(a+0xd4)) Call(0xb41a90,{0,0,0,0,a});
        Check(!vm.Top());
        U L=vm.Get();
        Call(0x46f8c0,{},{L,P("result")});
        std::printf(" [%s]",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
        Check(!vm.Run("result=''"));
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace airframe

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,
                     0x107ab40,0x107a7d0,0x107a830,0x107a890,0x107a8f0}) Call(f);
    int result=airframe::Cases<airframe::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}