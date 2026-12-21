#pragma once
#include "ai_occupancy.h"
#include "ai_brain_lua.h"
#include "command_list.h"
#include "../aiplacement_fixture.h"

namespace aiplacement {
using namespace aibrain32;
struct Original {
    script32::State vm;
    Sim sim;
    buildcheck::World world;
    buildcheck::Blueprint target,obstacle,generic;
    unit32::Unit units[population],builders[slots];
    cmdlist32::Command commands[slots];
    U reconVt[20]{},recon=P(reconVt);
    U sides[3][0x308/4]{};
    U enemies=1u<<indices[1];
    category32::Category structures{};
    U queries=0;
    Brain self;
    inline static Original* current=nullptr;
    static U __thiscall Lookup(void*,const char* name) {
        Check(!std::strcmp(name,"STRUCTURE"));
        ++current->queries;
        return P(&current->structures);
    }
    static U __thiscall Find(void* p,U) { return P(p); }
    U Map() { return P(&self)+0xc0; }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(sides);
        self.At(0xcc)=P(&sim);
        sim.rules.reply=target.Obj();
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        structures.Init();
        structures.helper=P(&sim.rules);
        structures.Add(32);
        for (U k=0;k<3;++k) {
            sides[k][0]=0x137c9bc;
            sides[k][2]=indices[k];
        }
        sides[0][0x128/4]=P(&enemies);
        sides[0][0x12c/4]=P(&enemies)+4;
        sides[0][0x270/4]=P(&recon);
        reconVt[19]=P(reinterpret_cast<void*>(Find));
        obstacle.vt[5]=0x5a7610;
        obstacle.data[0x5c/4]=32;
        obstacle.data[0xdc/4]=0x000f0202;
        generic.vt[5]=0x560ba0;
        generic.data[0xdc/4]=0x000f0302;
        generic.data[0xb0/4]=placement::Bits(1.5f);
        generic.data[0xb8/4]=placement::Bits(2.25f);
        for (U j=0;j<population;++j) {
            auto& u=units[j];
            world.Add(u,obstacle);
            Word(u.Obj()+0x198)=j+1;
            Word(u.Obj()+0x1b0)=P(sides[j%3]);
        }
        for (U i=0;i<slots;++i) {
            Call(0x795830,{builders[i].Obj()});
            builders[i].words[0]=0x13759e4;
            Call(0x4fb060,{},{commands[i].Addr()});
            commands[i].vt=0x137b770;
        }
        U info[4]{1,1,1,1};
        Check(Call(0x62ef70,{P(info)})==P(info));
        for (U w:info) Check(w==0);
        U map[3]{};
        Call(0x6357b0,{0,0,0,0,P(map)});
        U cell[2]{};
        Call(0x631280,{},{P(map),P(cell)});
        Call(0x631370,{P(map)});
        Check(!map[1] && !map[2]);
    }
    ~Original() {
        for (U i=0;i<slots;++i) {
            Call(0x795840,{0,builders[i].Obj()});
            Call(0x4fb400,{},{commands[i].Addr()});
        }
        structures.Reset();
        for (auto& u:units) world.grid.Remove(u.Entity());
        current=nullptr;
    }
    void Start(U i,const Board& board) {
        world.Begin(sim.data,target,board);
        for (U j=0;j<population;++j) {
            U f=Flags(i,j),u=units[j].Obj();
            Word(u+0x18c)=(f&1)<<8;
            Word(u+0x1a8)=(f&2)<<7;
            Word(u+0x758)=f&4 ? P(this):0;
            Word(u+0x31c)=f&8 ? 1<<19:0;
            world.Update(units[j],Location(i,j));
        }
        world.Sync();
        for (U j=0;j<slots;++j) {
            U u=builders[j].Obj();
            Word(u+0x18c)=j==1 || j==2 ? 256:0;
            Word(u+0x31c)=j==2 ? 1<<19:0;
            Word(u+0x1a8)=j==3 ? 256:0;
            auto cmd=commands[j].Addr();
            Word(cmd+0x5c)=j%2 ? obstacle.Obj():generic.Obj();
            Word(cmd+0x124)=2;
            auto pos=Target(i,j);
            std::memcpy(reinterpret_cast<void*>(cmd+0x130),&pos,sizeof pos);
        }
    }
    bool CheckSite(V pos,int side,int pad,bool) {
        return Call(0x62f040,{},{P(&self),P(&pos),target.Obj(),U(side),U(pad)})&255;
    }
    void Register(Reserve r) {
        U builder=r.unit<slots ? P(builders+r.unit):0;
        U command=r.command<slots ? P(commands+r.command):0;
        Call(0x62eeb0,{0,0,0,0,builder},{P(&self),command,U(r.x),U(r.z)});
    }
    void Expire(U u,U c) {
        Call(0x795840,{0,builders[u].Obj()});
        Call(0x4fb400,{},{commands[c].Addr()});
        Call(0x795830,{builders[u].Obj()});
        builders[u].words[0]=0x13759e4;
        Call(0x4fb060,{},{commands[c].Addr()});
        commands[c].vt=0x137b770;
    }
    void Show() {
        U hash=2166136261u,node=0,end=0,count=0;
        Call(0x6313a0,{P(&node),Map()});
        Call(0x6313b0,{P(&end),Map()});
        for (;node!=end;Call(0x636980,{0,0,P(&node)})) {
            U u=Word(node+20),c=Word(node+28);
            hash=Trace(hash,int(Word(node+12)),int(Word(node+16)),
                u ? (u-4-P(builders))/sizeof(builders[0]):slots,
                c ? (c-4-P(commands))/sizeof(commands[0]):slots);
            Check(++count<=self.At(0xc8));
        }
        Check(count==self.At(0xc8));
        std::printf("[%x]",hash);
    }
    std::string Script(const Board& b) {
        blueprint32::Run(vm,"sample("+std::to_string(b.center.x)+","+std::to_string(b.center.z)+")");
        return Result(vm)+" "+std::to_string(queries)+" "+sim.rules.lookup;
    }
    void Finish() {
        queries=0;
        Call(0x635780,{Map()});
        for (auto& u:builders) Check(!Word(u.Obj()+4));
        for (auto& c:commands) Check(!c.head);
    }
};
} // namespace aiplacement
