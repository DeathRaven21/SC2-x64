#include "ai_brain_lua.h"
#include "../aibrainlua_fixture.h"

namespace aibrainlua {
using namespace aibrain32;
// Root the argument outside the Lua error path. Lua 5.1 unwinds a failed
// callback with longjmp, bypassing any local C++ destructor.
static U argument[5]{},wrapper;
static int __cdecl Require(U) {
    Call(0x46f450,{0,P(argument)},{wrapper,1});
    Call(0x64df70,{0,0,0,0,0,P(argument)},{wrapper});
    return 0;
}

struct Original {
    script32::State vm;
    Sim sim;
    Brain self,other;
    Army army{self,sim},enemy{other,sim};
    Blueprint bp[4]{};
    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        other.Attach(vm,"other");
        for (U i=0;i<4;++i) {
            bp[i].ordinal=int(34+i);
            bp[i].spec=&sim.rules;
            army.stats.AddBlueprint("Units_Active",bp[i],float(i+1)*.75f);
        }
        PutCategory(vm,sim.rules,"even",{34,36});
        PutCategory(vm,sim.rules,"odd",{35,37});
        Check(!vm.Top());
        U ref[]{P(&self),Lookup(0x153fab0)};
        Check(Call(0x64f960,{},{P(ref)})==ref[0]);
        Check(Word(ref[1]+12)==2 && Word(ref[1]+0x30)-Word(ref[1]+0x2c)==20);
        Check(!std::strcmp(reinterpret_cast<char*>(Call(Slot(ref[1],3),{0,ref[1]})),"CAiBrain"));
        U copy[2]{};
        Check(Call(Slot(ref[0],0),{0,ref[0]})==ref[1]);
        Call(Slot(ref[0],1),{0,ref[0]},{P(copy)});
        Check(copy[0]==ref[0] && copy[1]==ref[1]);
        wrapper=P(vm.wrapper);
        U cb[7]{0x133b3ac,P("requireBrain"),P(""),P(""),0,P(reinterpret_cast<void*>(Require)),0};
        Call(0x501450,{0,P(cb)},{wrapper});
        blueprint32::Run(vm,"wrong={} num=1.25");
        U bad[13]{};
        Call(0x4fb060,{},{P(bad)});
        scripttask32::Attach(vm,P(bad),"wrong");
        for (U i=0;i<3;++i) {
            if (i==2) Call(0x4fb400,{},{P(bad)});
            blueprint32::Run(vm,failures[i]);
            Release(argument);
        }
        for (const char* name:{"num","brain","wrong","missing"}) {
            Call(0x46f8c0,{},{vm.Get(),P(name)});
            U pair[]{wrapper,1};
            for (U index:{1,2}) {
                pair[1]=index;
                U expected=U(index==1 && !std::strcmp(name,"num"));
                for (U fn:{0x500b30,0x651bc0}) Check((Call(fn,{P(pair)})&255)==expected);
            }
            Call(0x426690,{},{vm.Get(),1});
        }
    }
    void Step(unsigned i) {
        const char* args[]{"fixture","/NoAI"};
        Word(0x16875a0)=1+(i%4==0);
        Word(0x16875a4)=P(args);
        army.data[2]=i%17-1;
        army.data[0x190/4]=i%5;
        sim.option.enabled=i%3!=1;
        self.At(0x3c)=i%3 ? P(&other) : 0;
        enemy.brain=i%4 ? P(&other) : 0;
        sim.rules.reply=i%5 ? P(bp) : 0;
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf("%u %s [%s] [%s] [%s] %d %d\n",i,Result(vm).c_str(),
                    self.Text(0x40),self.Text(0x5c),sim.rules.lookup.c_str(),
                    sim.rules.calls,sim.rules.finds);
        Word(0x16875a0)=Word(0x16875a4)=0;
    }
};
} // namespace aibrainlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    using namespace aibrain32;
    Check(Call(0x62aba0)==0x18d56b8);
    Check(Call(0x63ab30)==0x1577cec);
    for (U dtor:{0x62b430,0x62b490}) {
        U copy[25]{};
        Call(0xb5cb00,{0,P(copy)});
        Call(0x62b4d0,{0,0,0,0,P(copy)});
        Check(copy[3]==2 && copy[12]-copy[11]==20);
        Call(dtor,{0,P(copy),0,0,P(copy)},{0});
        Check(copy[0]==0x131f4a4 && !copy[11]);
    }
    aibrain32::Bind(0x106cee0,0x106cfd0);
    aibrain32::Describe();
    int code=aibrainlua::Run<aibrainlua::Original>(argc,argv);
    Call(0x10a4ee0);
    Check(Word(0x18d56b8)==0x131f4a4);
    return code;
}
