#include "blueprint.h"
#include "console.h"
#include "entity_spawn.h"
#include "statvalues.h"
#include "../unitdebug_fixture.h"

namespace unitdebug {
using bvser32::Word;
// Keep the original command and stats-name formatting. The standalone
// armytrigger fixture covers the nonrecursive stats removal lock.
struct Army {
    U commands[22]{},stats[1]{};
    U economy[33]{};
    U obj[3]{P(commands),P(&tree),P(economy)},tree[2]{P(stats),P(this)};
    bool present[3]{};
    static U __thiscall GetEconomy(U* p) { return p[2]; }
    static U __thiscall GetStats(U* p) { return p[1]; }
    static void __thiscall Remove(U* p,const char* path) {
        auto* self=reinterpret_cast<Army*>(p[1]);
        for (U j=0;j<3;++j) if (DebugPath(j)==path) {
            self->present[j]=false;
            return;
        }
        std::abort();
    }
    ~Army() { Call(0x8a31b0,{0,P(economy)}); }
    Army() {
        Check(Call(0x8a2f60,{P(economy)})==P(economy));
        commands[0x24/4]=P(reinterpret_cast<void*>(&GetEconomy));
        commands[0x54/4]=P(reinterpret_cast<void*>(&GetStats));
        stats[0]=P(reinterpret_cast<void*>(&Remove));
    }
};
struct Original {
    script32::State vm;
    U data[0xb70/4]{},sim=P(data),bp[0x940/4]{};
    U head[3][12]{},body[3][24]{},motion[3][0x200/4]{};
    Army army;
    unit32::Unit units[3];
    Original() {
        Call(0xb7f3f0,{sim+0x58});
        Word(sim+0x954)=0xff;Word(sim+0x8dc)=P(vm.wrapper);
        for (U f:{0x1066630,0x1098040,0x1098090,0x1098220,
                  0x10768a0,0x1076910,0x1076980,
                  0x107bd90,0x107be00,0x107be70,0x107bee0,0x107bf50,0x107bfc0}) Call(f);
        // Exercise the CDamage count cleanup used while unwinding a constructor.
        auto& count=Word(Call(0x72b770)+0x24);
        Check(count==0);
        ++count;
        Call(0x72b650);
        Check(count==0);
        blueprint32::Run(vm,setup);
        for (U j=0;j<3;++j) {
            U u=units[j].Obj(),e=u+8;
            Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,("u"+std::to_string(j)).c_str());
            Word(u+0x198)=j+1;Word(u+0x19c)=P(bp);Word(u+0x1ac)=sim;
            stats32::Init(*reinterpret_cast<stats32::Text*>(e+0x288),statsNames[j]);
            Word(u+0x870)=P(head[j]);
            head[j][0]=head[j][1]=head[j][2]=P(head[j]);head[j][11]=0x101;
            Word(u+0x358)=j==1 ? 2:1;Word(u+0x8a0)=Bits(24.f);
            Word(u+0x2ac)=P(body[j]);
            Word(u+0x6e4)=Bits(32.f+j);Word(u+0x6e8)=Bits(11.5f*j);
            float parameters[10]={2,1,1,1,1,1,1,1,1,1};
            Call(0x785b60,{P(body[j]),P(parameters)},{0});
            motion[j][0]=u;
            if (j!=2) Word(u+0x758)=P(motion[j]);
        }
    }
    ~Original() {
        for (auto& unit:units) {
            if (auto request=Word(unit.Obj()+0x824)) {
                Call(0x401eb0,{request});
                Call(0xbbc8a0,{},{request});
            }
            Call(0x4034a0,{0,unit.Entity()+0x288});
            Call(0x4fb400,{},{unit.Entity()});
        }
        for (U f:{0x10aeb30,0x10aeac0,0x10aea50,0x10ae9e0,0x10ae970,0x10ae900,
                  0x10ab310,0x10ab2a0,0x10ab230}) Call(f);
        for (U offset:{0x90c,0x9fc,0xaac}) if (Word(sim+offset)) Call(0xbbc8a0,{},{Word(sim+offset)});
    }
    void Run(const Sample& s) {
        U members[3]{},selection[4]{0,0,P(members),P(members+s.n)};
        for (U j=0;j<3;++j) {
            U u=units[j].Obj();
            Word(u+0x154)=s.layer;
            Word(u+0x18c)=U(s.building && j==1)|(U(s.dead && j==0)<<8);
            members[j]=units[(j+s.first)%3].Entity();
        }
        *reinterpret_cast<unsigned char*>(sim+0x906)=s.cheats;
        blueprint32::Run(vm,"result=''");
        Call(0x861fa0,{},{sim,P(s.command.c_str()),0,0,P(selection)});
        for (U j=0;j<3;++j) {
            Word(units[j].Obj()+0x1b0)=P(army.obj);
            army.present[j]=true;
        }
        Call(0x861fa0,{},{sim,P(s.debug),0,0,P(selection)});
        Call(0x861fa0,{},{sim,P(s.economy),0,0,P(selection)});
        for (U j=0;j<3;++j) {
            Word(units[j].Obj()+0x1b0)=0;
            Emit(Word(units[j].Obj()+0x9aa)&255);
            Emit(army.present[j]);
            U u=units[j].Obj();
            Emit(Word(u+0x9a9)&255);Emit(Word(u+0x9b4)&255);
            U request=Word(u+0x824);
            Emit(request!=0);
            if (request) { Emit(Word(request+8));Emit(Word(request+12)); }
        }
        for (U p=Word(sim+0xaac);p!=Word(sim+0xab0);p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        Word(sim+0xab0)=Word(sim+0xaac);
        for (U j=0;j<3;++j) {
            Emit(Word(units[j].Obj()+0x154));
            for (U i=12;i<18;++i) Emit(motion[j][i]);
            for (U i=18;i<21;++i) Emit(body[j][i]);
        }
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        floats::Print(digest);
        std::printf("[%s]\n",blueprint32::Result(vm).c_str());
        Check(!vm.Top() && !taskcounts32::Count(0x72b770));
    }
};
} // namespace unitdebug

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    console32::PrepareOutput();
    Call(0x417a30);Call(0x420030);
    int result=unitdebug::Cases<unitdebug::Original>(argc,argv);
    console32::FinishCommands();
    weaponvm::Finish();
    return result;
}
