#include "attack_path_host.h"
#include "unit_weapon.h"
#include "../platoon_range_fixture.h"

namespace atRange {
using namespace platoon32;
struct Driver : attackPath::Original {
    U agents[N][0x48/4]{},pGroup[N]{},groups[N][0x5c/4]{};
    U attackers[N][0xb0/4]{},weaponType[0x3c0/4]{};
    weaponunit32::Weapon weapons[N];
    explicit Driver(Case t) : attackPath::Original(t.Map()) {
        Call(0x411510,{t.Seed(),0,P(rng)});
        Call(0x5aa410,{0,0,0,0,P(weaponType)+0x288});
        weaponType[0x84/4]=6;
        weaponType[0x12c/4]=t.Strict();
        Word(units[N-1].Obj()+0x1b0)=P(foe);
        Word(units[N-1].Obj()+0x154)=t.Layer();
        for (U j=0;j<t.Count();++j) {
            U u=units[j].Obj();
            auto p=t.Position(j);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&p,12);
            Word(u+0x1b0)=army;
            Word(u+0x18c)=t.Dead(j)?256:0;
            Word(u+0x358)=t.Map().Movement();
            Word(u+0x35c)=t.Map().Path();
            Word(u+0x738)=t.Allowed(j)?~0u:0;
            Word(u+0x768)=P(agents[j]);
            if (t.Group(j)) {
                groups[j][0x58/4]=Bits(t.Formation(j));
                pGroup[j]=P(groups[j]);
                agents[j][0x44/4]=P(pGroup+j);
            }
            if (t.Weapon(j)) {
                U w=weapons[j].Obj();
                Word(w+0x48)=P(weaponType);
                Word(w+0x7c)=t.Mask(j);
                Word(w+0x10c)=t.Enabled(j);
                Word(w+0xc4)=Bits(t.Range(j));
                Word(u+0x848)=P(attackers[j]);
                attackers[j][0]=0x1367f84;
                attackers[j][0x40/4]=u;
                attackers[j][0x44/4]=w;
            }
            if (!j) Word(Word(platoon.At(0x38))+0x28)=t.Squad(j);
            else Call(0x8421d0,{0,0,0,0,0,t.Squad(j)},{platoon.Obj(),u});
        }
    }
    ~Driver() { Call(0x5a7c20,{P(weaponType)+0x288}); }
    void Issue(int op,Case t) {
        cmdlist32::Vector result{};
        auto v=t.Goal();
        U out=P(&result),p=platoon.Obj(),e=units[N-1].Entity();
        switch (op) {
        case 0: Check(Call(0x845bd0,{0,e},{p,out,Bits(t.Limit())})==out); break;
        case 1: Check(Call(0x846000,{},{p,out,Bits(v.x),Bits(v.y),Bits(v.z)})==out); break;
        case 2: Check(Call(0x845250,{},{p,out,P(&v),Bits(t.Limit())})==out); break;
        }
        Value(rng[624]);
        Value(result.Size());
        for (U i=0;i<result.Size();++i) Value(Word(result.At(i)+0x40));
        Call(0x65a090,{0,0,0,0,out});
    }
};
} // namespace atRange
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=atRange::Cases<atRange::Driver>(argc>1?std::atoi(argv[1]):1152);
    porder::Finish();
    return result;
}
