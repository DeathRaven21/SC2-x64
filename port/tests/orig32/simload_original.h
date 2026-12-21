#pragma once
#include "simdrive_original.h"
#include "command_build.h"
#include "spatial_entities.h"
#include "script_task.h"
#include "../simload_fixture.h"

namespace simload {
struct World {
    static int __thiscall Fly(U task) { return int(Call(0x6621f0,{0,Word(task+24)+12})); }
    U airVT[2]{0,P(reinterpret_cast<void*>(Fly))};
    script32::State vm;
    simdrive::Driver drive;
    U s=drive.game.sim,u=drive.game.u[0].Obj(),v=drive.game.u[1].Obj();
    U order[0x190/4]{},c=P(order);
    U queue[2][12]{},rules[51]{},rule=P(rules),empty[10]{},db[22]{},children[2]{},p=0;
    spatial32::Space spatial{w,h};
    U definitions[5]{},armyVT[48]{},grid=P(drive.space.data())+0x50160;
    static U __thiscall Lookup(U self,const char*) { return self+4; }
    World(const simbeat::Trial& trial,const Map& map,Cell goal,Mode mode,float range,bool route=false,bool flying=false):drive(trial,map) {
        Check(!vm.Run(script));
        for (U a:{u,v}) {
            Call(0x4fb060,{},{a+8});unit32::SetupEntity(a+8,true);
            scripttask32::Attach(vm,a+8,a==u?"passenger":"carrier");
            Word(a+0x75c)=P(queue[a==v]);
        }
        Word(s+0x8dc)=P(vm.wrapper);
        rules[4]=drive.game.rules[4];rules[50]=P(reinterpret_cast<void*>(Lookup));
        Word(s+0x8cc)=P(&rule);
        auto owner=Call(0xb4dc70,{h,w},{P(&drive.paths),0});
        auto cells=reinterpret_cast<unsigned char*>(Word(Word(Word(owner))+12));
        std::memset(cells,1,w*h);
        if (mode==Split) cells[goal.z*w+goal.x]=2;
        drive.Begin(0,map.start[0],goal,false);
        if (flying) {
            drive.navigator[0][0]=0x13659d4;
            drive.navigator[0][0x78/4]=0;
            drive.steer[0][0]=P(airVT);
        }
        drive.terrain[4]=w;drive.terrain[5]=h;
        drive.Begin(1,goal,map.start[0],false);
        std::memcpy(armyVT,drive.game.armyVT,sizeof(drive.game.armyVT));
        armyVT[47]=P(reinterpret_cast<void*>(simdrive::Human));
        Word(Word(v+0x1b0))=P(armyVT);
        std::memcpy(drive.space.data()+1,spatial.grid,sizeof(spatial.grid));
        drive.terrain[6]=P(definitions);
        for (U bits:{grid-40,grid-20,grid}) Call(0xb5a790,{bits,w},{h});
        U b=P(drive.bp);
        drive.space[0]=s;
        Word(b+0x7f0)=Bits(range);Word(b+0x7f8)=3;Word(b+0x7fc)=4;
        Byte(b+0x801)=mode==Moving || mode==Ordered;
        Word(b+0x260)=Bits(mode==Moving?0:100);Word(b+0x360)=Bits(1);
        Byte(v+0x9af)=Byte(b+0x801);
        if (mode==Seabed) Word(v+0x154)=2;
        Word(v+0x1e8)=Word(v+0x1ec)=P(children);Word(v+0x1f0)=P(children+2);
        auto current=Word(s+0x9cc);
        Pair(P(db)+0x18);Word(s+0x9cc)=P(db);
        p=Call(0x6a7240,{},{v});Word(v+0x864)=p;
        if (route) {
            std::memcpy(db,reinterpret_cast<void*>(current),12);
            for (U unit:{u,v}) Word(unit+0x738)=~0u;
            Pair(c+0x34);Pair(c+0xf8);
            Word(c+0x100)=Word(c+0x10c)=c+0x110;Word(c+0x108)=c+0x120;
            Word(c+0x104)=c+0x118;Word(c+0x110)=u+8;Word(c+0x114)=v+8;
            Byte(c+0x120)=1;Word(c+0x98)=24;
            Word(c+0x124)=1;Word(c+0x128)=v+12;Word(c+0x13c)=~0u;
        }
        if (mode==Manual) return;
        auto start=[&](unsigned j) {
            auto& parent=drive.command[j];
            parent.unit=j?v:u;parent.sim=s;
            drive.Schedule(P(&parent),P(drive.commandVT),0x980);
            if (route) {
                Check(Call(0x6d3f30,{},{P(&parent),parent.unit,c})!=0);
            } else if (j) {
                U set[10]{},link=u+8;
                Pair(P(set));set[2]=P(&link);set[3]=set[4]=set[2]+4;set[5]=set[2];
                Check(Call(0x6fb660,{},{P(&parent),P(set)})!=0);
            } else Check(Call(0x6ca5e0,{0,0,0,0,v,P(&parent)})!=0);
        };
        if (mode==First) start(0);
        start(1);
        if (mode!=First && mode!=Timeout && mode!=Seabed) start(0);
        if (!route) Word(s+0x9cc)=current;
    }
    bool Tick(U frame) {
        drive.Advance(1);std::putchar('/');
        bool running=drive.command[0].thread || drive.command[1].thread;
        Show(drive.command[1].result);Show(drive.command[1].thread!=0);
        Show(Word(v+0x318));Show(Word(p+0x30));Show(Call(0x6a4ab0,{0,p}));
        Show(Word(v+0xb0));Show(Word(v+0xb8));
        if (frame%8==0 || !running) {
            drive.Record(0);drive.Record(1);
            for (U off:{0xc0,0xc4,0x11c,0x124}) Show(Word(p+off));
        }
        Show(Word(u+0x318));Show(Word(u+0xb0));Show(Word(u+0xb8));Show(Word(p+0x2c));
        Show(Word(u+0x77c)==v+4);Show(Byte(p+0x110));Show(Word(u+0x1f4)==v+12);
        std::putchar('\n');return running;
    }
    bool Loaded() { return Word(u+0x77c)==v+4; }
    void End() {
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        for (U bits:{grid-40,grid-20,grid}) Call(0xb5a800,{0,bits});
        Byte(u+0x18d)=1;Call(0x6a6cd0,{0,p},{1});
        for (U a:{u,v}) Call(0x4fb400,{},{a+8});
    }
};
} // namespace simload
