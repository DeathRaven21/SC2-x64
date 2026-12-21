#pragma once
#include "entity_class_world.h"
#undef Check
#include "sim_spawn.h"
#include "influence_map.h"
#include <vector>
#include "addweapon_bp.h"
#include "navigation_agent.h"
#include "../unitspawn_fixture.h"

namespace unitspawn {
using bvser32::Word;
using nav32::Byte;
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=1,empty[8]{},mask=0;
    U mesh[40]{},costumes[3][0x9c/4]{},categories[3][7]{},decor[3][2][21]{};
    U sets[2][0x70/4]{},entries[3][0x4c/4]{},preset[7]{},missing[3][7]{};
    static U __thiscall Mesh(Rules* self,U key) {
        return Byte(key+4)=='d'?P(self->mesh):0;
    }
    static U __thiscall Skin(Rules* self,U key) {
        auto i=Byte(key+4)-'a';Check(i>=0 && i<=2);return P(self->costumes[i]);
    }
    static U __thiscall SetFor(Rules* self,U key) {
        Check(Byte(key+4)=='s');return P(self->sets[0]);
    }
    static void Point(U vec,U start,U bytes) {
        Word(vec+4)=start;Word(vec+8)=Word(vec+12)=start+bytes;
    }
    static U __thiscall Lookup(Rules* self,const char* name) {
        return P(self->mask>>Key(name)&1?self->category:self->empty);
    }
    Rules():vt(methods) {
        methods[17]=P(reinterpret_cast<void*>(Mesh));
        methods[44]=P(reinterpret_cast<void*>(Skin));
        methods[45]=P(reinterpret_cast<void*>(SetFor));
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        spawn32::SetText(P(preset),"set");
        for (U i=0;i<3;++i) {
            spawn32::SetText(P(entries[i]),&"abc"[i]);
            spawn32::SetText(P(missing[i]),i==0?"body":i==1?"head":"missing");
            spawn32::SetText(P(categories[i]),i==0?"body":i==1?"head":"arms");
            U item=P(costumes[i]);
            spawn32::SetText(item+0x60,i==0?"base":"");
            Point(item+0x7c,P(categories[i]),28);
            Point(item+0x8c,P(decor[i]),168);
            auto* d=decor[i][0];
            spawn32::SetText(P(d),i==1?"-2":"root");spawn32::SetText(P(d+7),"decor");
            d[14]=Raw(.5f+i);d[15]=Raw(-2.f-i);d[16]=Raw(.125f);d[17]=Raw(8.f);
            d[18]=Raw(.5f*i);d[19]=Raw(-.125f);d[20]=Raw(.75f);
            spawn32::SetText(P(decor[i][1]),"root");spawn32::SetText(P(decor[i][1]+7),"unknown");
        }
        Point(P(sets[0])+0x60,P(entries),0x98);
        Point(P(sets[1])+0x60,P(entries[2]),0x4c);
        category[0]=empty[0]=P(this);category[4]=P(&bits);category[5]=category[4]+4;
    }
};
struct Set {
    U prev=P(this),next=P(this),start=P(items),finish=P(items),cap=P(items+4),original=P(items);
    U items[4]{};
};
struct Army {
    U* vt;
    U pad[0x310/4]{},methods[60]{};
    U brain[0x104/4]{},stats[11]{};
    scripttask32::Stage stages[6];
    Set set;
    static U __thiscall GetStats(Army* a) { return P(a->stats); }
    Army(U sim):vt(methods) {
        std::memcpy(methods,reinterpret_cast<void*>(0x137c9bc),sizeof methods);
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        Word(P(this)+0x268)=sim;Word(P(this)+0x26c)=P(brain);
        Call(0x4fb060,{},{P(brain)});
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));

        Word(P(this)+0x2f4)=P(&set);Word(P(this)+0x2f8)=Word(P(this)+0x2fc)=P(&set+1);
        for (U i=0;i<6;++i) brain[0xdc/4+i]=P(stages[i].data);
    }
    ~Army() {
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});Call(0x80af00,{P(stats)+0x14});Call(0x80aed0,{0,0,0,0,P(stats)});
        Call(0x4fb400,{},{P(brain)});
    }
};
struct Original : spawn32::World {
    Rules rules;
    Army army{sim};
    U luaHost[32]{},previous=Word(Word(vm.Get())+0x130);
    // The larger spatial index includes the raised-platform and reservation grids.
    std::vector<U> extra=std::vector<U>(0x50180/4);
    influence32::Map influence;
    U bp[0x940/4]{0x135aef0},b=P(bp),weapon[0x3e0/4]{},weapons[5]{};
    addweapon::Blueprint active[3];
    U stream[628]{},rawStates[2][16]{},created[8]{};
    U map[0x1578/4]{},physics[5]{},world=0;
    std::uint16_t samples[33*33]{};
    U heights[3]{P(samples),33,33},refs[12]{},paths[5]{0,P(refs),P(refs+6),P(refs+6),P(refs+12)};
    U group=P(paths),normal=sim+0x980;
    unsigned char cells[32*32]{};
    nav32::Grid grid{32,32,cells};
    Original() {
        spawn32::SetText(P(rawStates[0]),"Idle");
        spawn32::SetText(P(rawStates[1]),"Alive");
        spawn32::SetText(P(created),"Created");
        created[7]=1;rawStates[0][10]=P(created);
        rawStates[0][11]=rawStates[0][12]=P(created+8);
        rawStates[0][8]=rawStates[1][8]=~0u;rawStates[1][7]=1;
        Word(b+0x1fc)=P(rawStates);
        luaHost[31]=P(vm.wrapper);Word(Word(vm.Get())+0x130)=P(luaHost);
        Word(sim+0x924)=P(stream);Call(0x411580,{123,0,P(stream)});
        armies[0]=P(&army);
        extra[0]=sim;Call(0x52e390,{32,32,0,0,P(extra.data()+1)});Word(sim+0x928)=P(extra.data());
        Call(0xb58b20,{0,P(extra.data())+0x38});
        for(U j=0;j<2;++j) Call(0xb5a790,{P(extra.data())+0x50138+20*j,32},{32});
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Word(0x18cebbc)=0x7fc00000;Word(0x18f9ab8)=0;
        Check(!vm.Run(addweapon::setup));Check(!vm.Run(script));
        scripttask32::Attach(vm,P(army.brain),"brain");
        spawn32::SetText(b+8,"unit");spawn32::SetText(b+0x24,"alive");
        spawn32::SetText(b+0x40,"/units/u_unit.bp");spawn32::SetText(b+0x70,"/class.lua");
        spawn32::SetText(b+0x8c,"TypeClass");spawn32::SetText(b+0x424,"Default");
        for (auto offset:{0x49c,0x444,0x230,0x8a4}) spawn32::SetText(b+offset,"");
        Word(b+0x408)=Raw(80);Word(b+0x40c)=Raw(100);Word(b+0x440)=Raw(1);
        map[0x1428/4]=P(cells);map[0x142c/4]=map[0x1430/4]=32;
        Call(0x408d00,{normal});
        for (U i=0;i<12;++i) refs[i]=P(grid.owner);
        for (U i=0;i<33*33;++i) samples[i]=std::uint16_t(i*5);
        map[0]=P(heights);map[4]=map[5]=32;map[0x1534/4]=0;map[0x1538/4]=Raw(9);
        Word(0x18ca52c)=sim;Word(0x18ca514)=5;Byte(0x18ca50d)=0;
        Word(0x18df5cc)=0x7f800000;
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8d0)=P(map);Word(sim+0xab8)=P(physics);
        Word(sim+0x930)=P(&world);Word(sim+0x92c)=P(&group);
        influence.Init(sim,P(&army));
        Check(influence.raw[1]==1);
        Call(0x80b760,{0,P(&army)},{Raw(64)});
        Word(b+0xb0)=Raw(2);Word(b+0xb4)=Raw(3);Word(b+0xb8)=Raw(4);
        Word(b+0xbc)=Word(b+0xc0)=Word(b+0xc4)=Word(b+0xc8)=Word(b+0xcc)=Raw(1);
        Word(b+0x740)=Raw(40);Word(b+0x874)=Raw(.5f);
        Byte(b+0x884)=1;Byte(b+0x886)=1;Word(b+0x7fc)=7;
        Word(b+0x8e4)=P(weapons);Byte(P(weapon)+0x12b)=1;
    }
    ~Original() {
        influence.Reset();
        Word(Word(vm.Get())+0x130)=previous;
        for (auto offset:{8,0x24,0x40,0x70,0x8c,0x424,0x49c,0x444,0x230,0x8a4})
            Call(0x4034a0,{0,b+offset});
        for(U j=0;j<2;++j) Call(0xb5a800,{0,P(extra.data())+0x50138+20*j});
        Call(0x52e480,{0,0,0,0,P(extra.data()+1)});
        Call(0x408d40,{},{normal});Word(0x18ca52c)=0; }
    void Stats() {
        Show(influence.raw[7]);
        for (auto* name:stats) {
            U p=Call(0x64f9a0,{},{P(army.stats),P(name),0});
            Show(p?Word(p+0x24):0);
            Show(p && Word(p+0xb0)?Word(Word(Word(p+0xac))+16):0);
        }
    }
    void Trace(U u) {
        Stats();
        Show(Word(u+0x154));Show(Byte(u+0x18c));Show(Word(u+0xdc));
        for (U off:{0x9ad,0x9ae,0x9af,0x9b0}) Show(Byte(u+off));
        for (U off=0xa0;off<0xbc;off+=4) Show(Word(u+off));
        U mask=0;
        for (U off:{0x758,0x75c,0x760,0x764,0x768,0x848,0x84c,0x850,0x854,0x858,0x85c,0x860,0x864,0x2ac,0x1dc})
            mask=mask*2+(Word(u+off)!=0);
        Show(mask);Show(Word(u+0x94));Show(Word(u+0x18c)>>8&65535);
        Show(Word(u+0x324));Show(Word(u+0x330));Show(Word(u+0x358));Show(Word(u+0x35c));
        U attacker=Word(u+0x848);
        Show(attacker?(Word(attacker+0x94)-Word(attacker+0x90))/4:0);Show(Byte(u+0x9b2));
        Show(Word(u+0x734));Show(Byte(u+0x9b1));Show(Byte(u+0x2d4));
        if (U m=Word(u+0x758)) {
            Show(Word(m+4));Show(Word(m+0x4c));Show(Word(m+0x54));Show(Word(m+0x80));
        }
        Show(Word(head)==u+0x68);Show(Word(normal)==normal);Show(Word(normal+8)==normal+8);
        for (U i:{0,2,3}) {
            U stage=P(army.stages[i].data);
            Show(Word(stage)==stage);Show(Word(stage+8)==stage+8);
        }
    }
    void Test(const Sample& d) {
        unit32::Unit unit;
        U u=unit.Obj();
        Call(0xb428a0,{0,0,0,0,P(&world)});
        Word(b+0x200)=Word(b+0x204)=P(rawStates+(d.tree?2:0));
        Byte(b+0x3d8)=d.costume;
        Rules::Point(b+0x3dc,P(rules.preset),index&4?28:0);
        Rules::Point(b+0x3ec,P(rules.missing),index&8?84:0);
        spawn32::SetText(P(rules.costumes[2])+0x60,index&16?"other":"");
        rules.mask=d.mask;
        Byte(b+0x47e)=index%5==1;
        Word(b+0x650)=Raw(d.cap);
        Word(b+0x5d8)=d.carrier?0x100:0;
        Word(b+0xa8)=d.shape;Word(b+0x7b4)=d.type;
        Word(b+0x55c)=b;Word(b+0x560)=b+(d.build?28:0);
        Call(0xb7f3f0,{sim+0x58});
        U n=0;
        if (d.dummy) weapons[n++]=P(weapon);
        for (U i=0;i<d.count;++i) {
            active[i].Prepare(i,d);
            weapons[n++]=active[i].b;
        }
        if (d.dummy) weapons[n++]=P(weapon);
        Word(b+0x8e8)=P(weapons+n);
        spawn32::Creation data{};
        data.army=P(&army);data.bp=b;data.pose[2]=1;data.pose[4]=d.x;data.pose[5]=d.y;data.pose[6]=d.z;
        data.flag24=d.preserve;data.flag25=d.layer!=0;data.mode=d.layer;data.flag30=d.instant;
        if (d.service) { u=Call(0x87bd40,{0,0,0,0,P(&data)},{1});Check(u); }
        else Check(Call(0x7958b0,{},{u,P(&data)})==u);
        U id=Word(u+0x198);
        Show(id);Check(Find(id)==u+8);
        Trace(u);
        std::vector<U> records;
        for (int run=0;run<2;++run) {
            if (run) {
                if (d.costume && (index&32)) Call(0x7afaa0,{},{Word(u+0x840),P(rules.sets[1]),1});
                Call(0x7a1580,{0,u});
            }
            U end=Word(u+0x108);
            Show((end-Word(u+0x104))/52);
            for (U ptr=Word(u+0x104);ptr!=end;ptr+=52) {
                Check(Word(ptr)==P(rules.mesh));
                for (U i=4;i<=40;i+=4) Show(Word(ptr+i));
            }
            for (U off:{0x830,0x834,0x83c,0x840}) Show(Word(u+off)!=0);
            if (U t=Word(u+0x830)) {
                Show(Word(Word(t+4)+12));Check(Word(t+0x1c)==Word(u+0x834));
                Show(Word(Word(u+0x83c)+8));
                if (!run) for (int j=0;j<2;++j) {
                    records.push_back(Word(Word(t+16)+4*j));
                    U links=Word(Word(t+24)+4*j);
                    records.push_back(links);
                    for (U k=0;k<Word(links);++k) records.push_back(Word(Word(links+4)+4*k));
                }
            }
        }
        unit32::Unit guard;
        if (index%3==1) Call(0x799cb0,{},{guard.Obj(),u});
        Show(Word(guard.Obj()+0x79c)!=0);
        if (index%4==1) {
            U agent=Word(u+0x768);
            if (agent) Word(agent+0xf0)=0x1002a;
            Call(0x7989d0,{u});
            if (agent) {
                Show(Word(agent+0xf0));
                Show(Word(agent+0xd4)!=0);
            }
        }
        Show(Word(Call(0x7a3d10)+0x24));
        Show((army.set.finish-army.set.start)/4);
        if (d.service) Call(0x795810,{0,u},{1});
        else Call(0x797c40,{},{u});
        // The x86 CAnimTree frees its arrays but leaves each plain record allocated.
        for (U p:records) Call(0xefe003,{},{p});
        Show(Word(guard.Obj()+0x79c)!=0);
        if (index%3==1) Check(Byte(guard.Obj()+0x9b2));
        Stats();
        Show(Word(Call(0x7a3d10)+0x24));
        Show((army.set.finish-army.set.start)/4);
        Call(0x408ec0,{0,stage});
        Call(0x408ec0,{0,normal});
        for (auto& stage:army.stages) stage.Tick();
        Check(Word(db+0x18)==db+0x18 && Word(head)==head && !Find(id));
        Call(0xb42900,{0,0,0,0,0,P(&world)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace unitspawn

template<class Driver> int RunSpawnFixture(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    // Blueprint registration substitutes a narrow type_info::name shim.
    // Restore the original routine for the Unit instance counter at 0x7a3d10.
    auto* typeName=reinterpret_cast<void*>(0xefdd2e);
    unsigned char original[5];std::memcpy(original,typeName,5);
    entityclass::Prepare();
    std::memcpy(typeName,original,5);
    nav32::Redirect();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x106e400,0x106e430,0x1074bb0,0x1098220,
                    0x1075b10,0x1075b70,0x1075bc0,0x1075c10,0x1075c40,0x71b1d0}) Call(f);
    using bvser32::Word;
    Word(0x18d3b54)=0xff800000;
    int rc=unitspawn::Cases<Driver>(argc,argv);
    weaponvm::Finish();return rc;
}
