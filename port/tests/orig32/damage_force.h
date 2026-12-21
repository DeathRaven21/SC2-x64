#pragma once
#include "damage_area.h"
#include "../damageforce_fixture.h"

namespace force {
struct World : damagearea::Original {
    unit32::Unit units[num];
    U blueprints[num][0x900/4]{},motions[num][0x200/4]{},bodies[num][24]{};
    U collisions[num][8]{},rng[625]{};
    World() {
        for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
        blueprint32::Run(vm,script);
        Word(sim+0x924)=P(rng);
        for (U j=0;j<num;++j) {
            U u=units[j].Obj(),e=u+8;
            Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
            Word(u+0x1ac)=sim;Word(u+0x19c)=P(blueprints[j]);
            Word(u+0x2ac)=P(bodies[j]);Word(u+0xa0)=Bits(1);
            Word(e+0x1d4)=P(collisions[j]);
            Word(e+0x190)=j+n+1;
            Word(e+0x1a8)=P(armies+(j&1));
            blueprints[j][0x5c/4]=j==5?9:3;
            scripttask32::Attach(vm,e,("u"+std::to_string(j)).c_str());
            space.Add(e,j==6?0x200:0x100);
        }
    }
    ~World() {
        for (auto& unit:units) {
            space.Remove(unit.Entity());Call(0x4fb400,{},{unit.Entity()});
        }
    }
    void Begin(const Trial& t) {
        Configure(t);
        Call(0x411580,{t.mask,0,P(rng)});
        for (U j=0;j<num;++j) {
            U u=units[j].Obj(),e=u+8,m=P(motions[j]);
            std::memset(motions[j],0,sizeof motions[j]);Word(m)=u;
            Word(u+0x758)=t.HasMotion(j)?m:0;
            Word(u+0x358)=t.Air(j)?2:1;
            Word(u+0x154)=t.Air(j)?16:1;
            Word(u+0x18c)=U(t.Building(j))|(U(t.Dead(j))<<8);
            float params[]{1+j*.625f,1,1,1,.15f,.25f,2.f,0,0,0};
            Call(0x785b60,{P(bodies[j]),P(params)},{0});
            auto& shape=t.shapes[j];
            Vec extent{shape.radius,shape.radius,shape.radius},zero{};
            gpg::AxisAlignedBox box{shape.center-extent,shape.center+extent};
            Call(0x531110,{0,P(&shape),P(&zero)},{P(collisions[j])});
            std::memcpy(&Word(e+0x24c),&box,sizeof box);
            space.Update(e,&shape.center,&box);
        }
    }
    void Trace() {
        std::printf("%u [%s] ",rng[624],blueprint32::Result(vm).c_str());
        for (U j=0;j<num;++j) {
            auto* m=motions[j];
            std::printf("%u/%u ",Word(units[j].Obj()+0x154),m[0x78/4]);
            Print(bodies[j]+18,3); Print(m+0x30/4,3); Print(m+0x108/4,3);
        }
        std::putchar('\n');Check(!vm.Top());
    }
};
} // namespace force