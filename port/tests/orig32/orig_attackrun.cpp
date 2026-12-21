#include "unit_runtime.h"
#include "build_occupancy.h"
#include "../attackrun_fixture.h"

namespace attackrun {
using bvser32::Word;
struct Original {
    occupancy::Spatial terrain;
    U raw[0xb70/4]{},s=P(raw),rng[628]{};
    U bp[0x950/4]{0x135aef0},b=P(bp),opponent[0x950/4]{0x135aef0};
    unit32::Unit unit,other;
    U u=unit.Obj(),v=other.Obj(),army[0x360/4]{0x137c9bc};
    U motion[0x200/4]{u},m=P(motion),flight[0x200/4]{v},body[24]{};
    U target[8]{0,0,0,0,0,0,~0u,0};
    Original() {
        Word(s+0x8d0)=P(terrain.map);Word(s+0x924)=P(rng);
        Word(u+0x1ac)=Word(v+0x1ac)=s;Word(u+0x1b0)=P(army);
        Word(u+0x19c)=b;Word(v+0x19c)=P(opponent);
        Word(v+0x758)=P(flight);Word(v+0x2ac)=P(body);Word(v+0xd8)=Bits(1);
        body[5]=body[6]=body[7]=body[14]=Bits(1);body[22]=Bits(.875f);
        flight[12]=Bits(.0625f);flight[14]=Bits(-.09375f);
        terrain.map[2]=2;terrain.map[3]=1;terrain.map[4]=14;terrain.map[5]=15;
    }
    void Begin(const Sample& t) {
        terrain.Begin(t.map);
        Call(0x411580,{t.seed,0,P(rng)});army[0x194/4]=t.full;
        std::memcpy(&Word(u+0xb0),&t.position,12);Word(u+0x31c)=0;
        Word(v+0xa0)=Bits(1);
        std::memcpy(&Word(v+0xb0),&t.goal,12);std::memcpy(&Word(v+0xcc),&t.before,12);
        Word(v+0x154)=t.air?16:1;Word(v+0x358)=t.air?2:1;
        U a=b+0x2d4;
        Word(a+0x60)=Bits(t.speed);Word(a+0x64)=Bits(t.minimum);
        Word(a+0x10)=Bits(t.trigger);Word(a+0x14)=Bits(t.retreat);
        Word(a+0x6c)=Bits(t.ahead);Word(a)=U(t.nearby)<<8;
        Word(a+0x80)=Bits(t.threshold);Word(a+0x70)=Bits(t.randomDistance);
        Word(a+0x74)=Bits(t.combatLow);Word(a+0x78)=Bits(t.combatHigh);
        Word(b+0x724)=Bits(t.lowHeight);Word(b+0x738)=Bits(t.highHeight);
        opponent[0xb4/4]=Bits(t.hullHeight);
        std::memcpy(&Word(v+0x1b4),&Word(v+0xa0),28);
        opponent[0x738/4]=Bits(t.lowHeight*float(1+t.i%8));
        Word(u+0x6c8)=Bits(t.factor);Word(u+0x6dc)=Bits(t.close);Word(u+0x6e0)=Bits(t.away);
        Word(m+0xa4)=t.timer;Word(m+0xa8)=t.turns;Word(m+0xa0)=t.mode;
        target[0]=t.kind;Call(0x664000,{P(target)+4,t.kind==1?v+8:0});
        std::memcpy(target+3,&t.goal,12);target[7]=t.lead;
    }
    void Run(U tick,Vector3 forward,Vector3& goal) {
        Word(s+0x920)=tick;
        Call(0x7b6f30,{P(&forward)},{m,P(target),P(&goal)});
        Show(Word(m+0xa0));Show(Word(m+0xa4));Show(Word(m+0xa8));
        Show(Word(u+0x31c));Show(rng[624]);
    }
    void End() { Call(0x664000,{P(target)+4,0}); }
};
} // namespace attackrun

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040}) Call(f);
    return attackrun::Cases<attackrun::Original>(argc,argv);
}
