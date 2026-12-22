#include "platoon_lua.h"
#include "spatial_entities.h"
#include "unit_weapon.h"
#include "../platoonprioritylua_fixture.h"

namespace platoonprioritylua {
using bvser32::Word;
struct Original : platoonlua32::World<N> {
    spatial32::Space space{16,16};
    struct Recon {
        U* vt=table;
        U table[21]{};
        bool visible[N]{};
        static U __thiscall Blip(Recon* self,U unit) {
            U id=Word(unit+0x198)-0x400000;
            aibrain32::Check(id<N);
            return self->visible[id]?P(self):0;
        }
        Recon() { table[19]=P(reinterpret_cast<void*>(Blip)); }
    } recon;
    U enemy[0x308/4]{0x137c9bc,0,5},bits=1<<5;
    U bp[N][0x60/4]{},weapon[0x3c0/4]{},attackers[2][0xb0/4]{},slots[2]{};
    weaponunit32::Weapon guns[2];
    category32::Category all{};
    inline static Original* current=nullptr;
    static U __thiscall Lookup(void*,const char* name) {
        aibrain32::Check(!std::strcmp(name,"ALLUNITS"));
        return P(&current->all);
    }
    Original() : World(init) {
        current=this;
        world.sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        all.Init();all.helper=P(&world.sim.rules);
        world.sim.data[0x928/4]=P(&space);
        Word(side+0x270)=P(&recon);
        Word(side+0x128)=P(&bits);
        Word(side+0x12c)=P(&bits)+4;
        Call(0x5aa410,{0,0,0,0,P(weapon)+0x288});
        weapon[0x84/4]=6;
        for (int i=0;i<N;++i) {
            U u=units[i].Obj();
            Word(u+0x19c)=P(bp[i]);
            Word(u+0x1ac)=P(&world.sim);
            Word(u+0x1b0)=side;
            bp[i][0x5c/4]=32+i;
            if (i>=2) {
                space.Add(u+8,0x100);
                all.Add(32+i);
                continue;
            }
            U a=P(attackers[i]),w=guns[i].Obj();
            slots[i]=w;
            Word(a)=0x1367f84;Word(a+0x40)=u;
            Word(a+0x90)=P(slots+i);Word(a+0x94)=P(slots+i+1);
            Word(w+0x48)=P(weapon);Word(w+0x54)=u;
            Call(0x8421d0,{0,0,0,0,0,1},{p[0].Obj(),u});
        }
        aibrain32::PutCategory(vm,world.sim.rules,"all",{34,35,36});
        aibrain32::PutCategory(vm,world.sim.rules,"first",{34,36});
        aibrain32::PutCategory(vm,world.sim.rules,"second",{35});
        aibrain32::PutCategory(vm,world.sim.rules,"last",{36});
    }
    ~Original() {
        for (int i=2;i<N;++i) space.Remove(units[i].Entity());
        Call(0x5a7c20,{P(weapon)+0x288});
        all.Reset();
        current=nullptr;
    }
    void Set(Scenario s) {
        for (int i=0;i<2;++i) {
            auto u=units[i].Obj();
            Word(u+0x848)=s.Attacker(i)?P(attackers[i]):0;
            Word(slots[i]+0x7c)=s.Mask(i);
            Word(u+0x18c)=s.Building(i)|(s.Dead(i)<<8);
        }
        for (int i=2;i<N;++i) {
            auto u=units[i].Obj(),e=u+8;
            Word(u+0x1b0)=s.Own(i)?side:P(enemy);
            recon.visible[i]=s.Visible(i);
            Word(e+0x14c)=s.Layer(i);
            Word(u+0x18c)=s.Dead(i)<<8;
            Word(e+0x88)=s.Flag(i)?2:0;
            Word(u+0x318)=s.Attached(i)?1<<14:0;
            auto v=s.Position(i);
            Point box[]={{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}};
            space.Update(e,&v,box);
        }
    }
};
} // namespace platoonprioritylua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonlua32::Prepare({0x107ef10,0x107ef20});
    spatial32::Prepare();
    Call(0x1067a50);
    Call(0xb661b0);
    return platoonprioritylua::RunTests<platoonprioritylua::Original>(argc,argv);
}
