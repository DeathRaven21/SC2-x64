#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "sim_spawn.h"
#include "sim_unit_map.h"
#include "path_obstacles.h"
#include "command_list.h"
#include "../ainear_fixture.h"

namespace aineartest {
using namespace aibrain32;
using spawn32::Capture;
struct Original {
    script32::State vm;
    Sim sim;
    Brain self;
    U army[0x310/4]{0x137c9bc};
    unitmap32::DB<1> db;
    buildcheck::World world;
    buildcheck::Blueprint target;
    unit32::Unit created,producer;
    U builder[0x70/4]{0x1364dcc},links[count][2]{};
    cmdlist32::Command commands[count];
    pathstamp32::Paths<2> paths;
    U prev=0;
    Input* active=nullptr;
    Output out;
    static inline Original* current=nullptr;
    static U __stdcall Construct(U memory,spawn32::Creation* c) {
        Check(c->army==P(current->army) && c->bp==current->target.Obj() && !c->builder && !c->data[0]);
        Check(c->flag24 && !c->flag25 && c->mode==0 && c->flag30);
        current->out.Save(*current->active,current->paths.Count(),c->pose);
        return Capture::Construct(memory,c);
    }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(army);
        self.At(0xcc)=P(&sim);
        army[2]=2;
        army[0x268/4]=P(&sim);
        army[0x26c/4]=P(&self);
        sim.data[0x9cc/4]=P(&db);
        sim.rules.reply=target.Obj();
        target.vt[5]=0x5a7610;
        target.data[0x650/4]=placement::Bits(1);
        Get(P(vm.wrapper),created.words+10,"created");
        prev=Word(Word(vm.Get())+0x22c);
        Word(Word(vm.Get())+0x22c)=P(&sim);
        Capture::reply=created.Obj();
        HookJump(0x7958b0,reinterpret_cast<void*>(Construct));
        db.nodes[0].key=1;
        db.nodes[0].value=producer.Entity();
        Word(producer.Obj()+0x85c)=P(builder);
        builder[0x64/4]=P(links);
        builder[0x68/4]=P(links+count);
        for (U j=0;j<count;++j) {
            U c=commands[j].Addr();
            links[j][0]=c+4;
            Word(c+0x34)=Word(c+0x38)=c+0x34;
        }
    }
    ~Original() {
        Word(Word(vm.Get())+0x22c)=prev;
        Release(created.words+10);
        current=nullptr;
    }
    void Step(U i,Input& q) {
        out={};
        active=&q;
        army[0x30c/4]=q.ignore;
        Call(0x80b6f0,{0,P(army)},{P(q.start)});
        world.Begin(sim.data,target,q);
        world.Sync();
        target.data[0x890/4]=P(q.stamp.data());
        target.data[0x894/4]=P(q.stamp.data())+q.stamp.size();
        sim.data[0x92c/4]=P(&paths.owner);
        for (U j=0;j<2;++j) paths.grid[j]={16,16,0,0,q.map[j]};
        Word(producer.Obj()+0x758)=q.motion ? P(this):0;
        std::memcpy(reinterpret_cast<void*>(producer.Obj()+0xb0),&q.from,sizeof q.from);
        for (U j=0;j<count;++j) {
            U c=commands[j].Addr();
            Call(0x6a0b70,{c+0x124,P(q.targets+j)});
            Word(c+0x148)=0;
        }
        blueprint32::Run(vm,q.sample);
        out.Show(i,Result(vm),world.storage[0x50174/4]&1);
        Check(!paths.Count());
        for (auto& item:commands) {
            U c=item.Addr();
            for (U j=0;j<3;++j) placement::Word(Word(c+0x130+4*j));
            if (Word(c+0x148)&0x100)
                for (U j=0;j<3;++j) placement::Word(Word(c+0xa4+4*j));
        }
        for (U n=0;n<2;++n) {
            U bits=world.terrain.BitsAt(n);
            for (U row=0;row<16;++row) placement::Word(Word(Word(bits)+4*row));
        }
        Word(producer.Obj()+0x85c)=0;
        target.data[0xdc/4]=(target.data[0xdc/4]&0xffff0000u)|0x0303;
        U cell=0x40005;
        placement::Word(Call(0x83aeb0,{0,target.Obj(),P(&cell)})&255);
        placement::Word(Call(0xb4c5c0,{0,0,0,0,0,P(paths.path)},{cell})!=0);
        placement::Word(q.Hash());
        U ok=i%3==0 ? Call(0x83aef0,{},{5,4}):
             i%3==1 ? Call(0x83af20,{P(&cell)}):Call(0xb4dc40,{0,P(&paths.owner)},{cell});
        placement::Word(ok&255);
        placement::Word(Call(0xb4c5c0,{0,0,0,0,0,P(paths.path)},{cell})!=0);
        Word(producer.Obj()+0x85c)=P(builder);
        Capture::Reset();
    }
};
} // namespace aineartest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    pathstamp32::Prepare();
    Call(0x106d0a0);
    aibrain32::Describe();
    return aineartest::Cases<aineartest::Original>(argc>1 ? std::atoi(argv[1]):512);
}
