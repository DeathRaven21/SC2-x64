#pragma once
#include "unitspawn.h"
#include "../unitfire_fixture.h"

namespace unitfire {
struct Driver : Original {
    Army opposing{sim};
    influence32::Map opponentMap;
    U shot[0x280/4]{0x13544b8},projectile=P(shot),prev;
    U methods[20]{},recon=P(methods),varMethods[3]{0,0,P(reinterpret_cast<void*>(Value))};
    U var[2]{P(varMethods)},values[1]{P(var)};
    static inline U resolved;
    static U __thiscall Value(U x) { return x+4; }
    static U __thiscall Lookup(void*,U name) {
        return !std::strcmp(spawn32::Text(name),"shot")?resolved:0;
    }
    static U __thiscall FindBlip(U*,U) { return 0; }
    Driver() {
        for (U fn:{0x78dfd0,0x406860,0x10663a0,0x7dceb0,0x1066630}) Call(fn);
        unit32::RegisterUnits(false,true,false);
        Call(0x1079620);
        for (U f=0x107c6c0;f<=0x107c980;f+=16) Call(f);
        for (U f=0x10797e0;f<0x10799f0;f+=16) Call(f);
        for (U f:{0x107b260,0x107f8b0,0x107f8c0,0x107f8d0,0x107f8e0,0x107f8f0,
                  0x107f900,0x107f910,0x107f940,0xb661b0,0x107fdf0}) Call(f);
        prev=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),sim});
        Word(0x18dd01c+12)=0;Word(sim+0x9fc)=P(values);Word(sim+0xa00)=P(values)+4;
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        auto bind=[&](U id,const char* name) {
            U table[5]{};
            Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{id,P(table)});
            blueprint32::Set(vm.Get(),table,name);blueprint32::Release(table);
        };
        bind(0x1577d9c,"projectile_methods");
        bind(0x1577d24,"unit_methods");
        bind(0x1577dbc,"weapon_methods");
        blueprint32::Run(vm,battleScript);
        rules.methods[18]=P(reinterpret_cast<void*>(Lookup));resolved=projectile;
        methods[19]=P(reinterpret_cast<void*>(FindBlip));Word(P(&army)+0x270)=P(&recon);
        Word(P(&army)+0x2b8)=P(influence.raw);
        armies[1]=P(&opposing);
        Word(armies[1]+8)=1;Word(armies[1]+0x270)=P(&recon);
        scripttask32::Attach(vm,P(opposing.brain),"other_brain");
        opponentMap.Init(sim,armies[1]);Word(armies[1]+0x2b8)=P(opponentMap.raw);
        Call(0x80b760,{0,armies[1]},{Raw(64)});
        for (U i=0;i<2;++i) {
            U owner=armies[i];
            Word(owner+0x108)=owner+0x118;Word(owner+0x10c)=owner+0x11c;Word(owner+0x118)=1u<<i;
            Word(owner+0x128)=owner+0x138;Word(owner+0x12c)=owner+0x13c;Word(owner+0x138)=2u>>i;
        }
        spawn32::SetText(projectile+8,"shot");spawn32::SetText(projectile+0x24,"");
        spawn32::SetText(projectile+0x40,"/projectiles/shot_proj.bp");
        spawn32::SetText(projectile+0x70,"/shot.lua");spawn32::SetText(projectile+0x8c,"TypeClass");
        spawn32::SetText(projectile+0x1bc,"");
        Word(projectile+0xac)=1;Word(projectile+0x204)=Raw(1);Byte(projectile+0x274)=1;
        Word(b+0x224)=2;Word(b+0x690)=2;
        Word(b+0x200)=Word(b+0x204)=P(rawStates);
        Word(b+0x55c)=Word(b+0x560)=b;
        Sample spec(0);spec.count=1;spec.manual=spec.wait=0;spec.rate=.5f;
        active[0].Prepare(0,spec);
        U gun=active[0].b;
        spawn32::SetText(gun+0x60,"shot");spawn32::SetText(gun+0x2b0,"Normal");
        // Match the blueprint defaults captured in the saved attributes.
        Word(gun+0xac)=Raw(2);Word(gun+0xcc)=Raw(.01f);Word(gun+0x114)=Raw(1);
        Word(gun+0xdc)=Raw(20);weapons[0]=gun;
    }
    ~Driver() {
        opponentMap.Reset();
        for (U off:{8,0x24,0x40,0x70,0x8c,0x1bc}) Call(0x4034a0,{0,projectile+off});
        Call(0xecd720,{},{vm.Get(),prev});
    }
    void Test(const Sample&) { Battle([](auto,auto) {}); }
    template<class Checkpoint> void Battle(Checkpoint checkpoint) {
        Battle(checkpoint,[](auto,auto,auto,const Shot& q) { return q.Remaining(); });
    }
    template<class Checkpoint,class Impact> void Battle(Checkpoint checkpoint,Impact impact) {
        Shot q(index);
        blueprint32::Run(vm,"ready()");
        Call(0xb428a0,{0,0,0,0,P(&world)});
        Call(0xb7f3f0,{sim+0x58});Word(sim+0x920)=100+30*index;
        Word(projectile+0x20c)=Raw(q.speed);
        Word(b+0x400)=Raw(q.reduction);Word(b+0xa8)=q.shape;
        Word(active[0].b+0xb0)=Raw(q.amount);
        Byte(active[0].b+0x12a)=!q.enemy;
        auto spawn=[&](U team,float z) {
            spawn32::Creation data{};
            data.army=team;data.bp=b;data.pose[0]=1;data.pose[4]=q.x;data.pose[5]=14;data.pose[6]=z;
            data.flag25=data.flag30=true;data.mode=1;
            U u=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
            Check(u && Word(u+0x154)==1);
            return u;
        };
        Word(b+0x8e8)=P(weapons);
        U victim=spawn(armies[q.enemy],q.goal);
        Word(b+0x8e8)=P(weapons+1);
        U from=spawn(armies[0],q.z);
        U a=Word(from+0x848);
        Check(a && Word(a+0x94)==Word(a+0x90)+4);
        U w=Word(a+0x44);
        Check(w && Word(w+0x4c)==projectile && !Word(victim+0x848));
        Check(Word(victim+0x1b0)==armies[q.enemy]);Show(q.enemy);
        Show(Word(from+0x198));Show(Word(victim+0x198));
        if (!((index/5)&1)) checkpoint(from,victim);
        a=Word(from+0x848);w=Word(a+0x44);
        U desired[8]{};
        Call(0x6574d0,{0,victim+8},{P(desired)});
        Call(0x6946b0,{0,a},{P(desired)});
        Call(0x664000,{P(desired+1),0});
        if ((index/5)&1) checkpoint(from,victim);
        a=Word(from+0x848);w=Word(a+0x44);
        U p=0;
        bool pending=false;
        for (U t=0;t<14;++t,++Word(sim+0x920)) {
            army.stages[2].Tick();
            Show(Word(a+0x88));Show(Word(w+0xa0));Show(Word(w+0x5c));
            Show(Word(Word(w+0x58)+0x24));
            if (!p) {
                for (U link=Word(head);link!=head;link=Word(link))
                    if ((Word(link-0x60+0x190)>>28)==1) p=link-0x60;
                if (!p) continue;
                Check(Call(0x7895c0,{p})==from+8 && Word(p+0x338)==Raw(q.amount));
                Show(Word(p+0x190));
            }
            Call(0x408ec0,{0,stage});
            Show(Word(p+0x334));Show(Word(p+0x38c));Show(Word(p+0x1c4));
            Call(0x75e9d0,{},{p});
            if (pending) break;
            float interval;
            std::memcpy(&interval,&Word(p+0x334),4);
            pending=interval>=0;
        }
        float remaining=impact(from,victim,p,q);
        Show(Word(victim+0x94));
        Check(p && pending && Word(w+0xa0)==1);
        blueprint32::Run(vm,"assert(finished and damaged)");
        Check(Word(victim+0x94)==Raw(remaining));
        U id=Word(p+0x190);
        Call(0x760110,{0,p});Call(0x76ce40,{},{db});
        Call(0x795810,{0,from},{1});Call(0x795810,{0,victim},{1});
        Check(!taskcounts32::Count(0x7a3d10) && !Find(id));
        Check(Word(db+0x18)==db+0x18 && Word(head)==head);
        Call(0x408ec0,{0,stage});Call(0x408ec0,{0,normal});
        for (auto& s:army.stages) s.Tick();
        for (auto& s:opposing.stages) s.Tick();
        Call(0xb42900,{0,0,0,0,0,P(&world)});
        std::puts(blueprint32::Result(vm).c_str());
    }
};
} // namespace unitfire
