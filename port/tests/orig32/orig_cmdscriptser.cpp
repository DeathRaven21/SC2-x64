#include "script_task.h"
#include "command_build.h"
#include "../cmdscriptser_fixture.h"

namespace cmdscriptser {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using cmdlist32::Bind;
static U type;

struct Original {
    script32::State vm;
    unit32::Unit unit;
    cmdlist32::Command command;
    U raw[0xb70/4]{0x1381b24};
    U u=unit.Obj(),sim=P(raw),result=0;
    Original() {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Word(u+0x1ac)=sim;Word(sim+0x8dc)=P(vm.wrapper);
    }
    static void Init() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        for (U f:{0x1065d30,0x1065d50,0x1065d80,0x1065dc0,
                  0x1071d00,0x1071d20,0x1071d60,0x107fdd0,0x1071d80,
                  0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,
                  0x6f7be0,0x6f7c10,0x6f89a0,0x6f7c40,0x1074140,0x1074180,0xb661b0}) Call(f);
        type=bptest::Describe(0x154944c,0xb8);
        Check(Call(0x6f8930)==type && Word(type+20)==0x6f7bd0 && Word(type+28)==0x6f7bc0);
        U funcs[26]{};
        Call(0x6f8950,{P(funcs)});
        for (U j:{18,20,21,23}) Check(funcs[j]==Word(type+j*4));
        funcs[18]=funcs[20]=funcs[21]=funcs[23]=0;
        Call(0x6f8a50,{P(funcs)});Call(0x6f8a60,{P(funcs)});
        for (U j:{18,20,21,23}) Check(funcs[j]==Word(type+j*4));
        U ref[2]{},buf[0xb8/4]{};
        Call(Word(type+0x54),{},{P(ref),P(buf)});
        Check(ref[0]==P(buf) && ref[1]==type && !buf[7] && !buf[28] && !buf[29] && !buf[44]);
        script32::State vm;Check(!vm.Run("blank={}"));
        scripttask32::Attach(vm,P(buf)+0x30,"blank");
        U weak[2]{};
        Call(0x6f8a00,{P(weak),P(buf)});Check(weak[0]==P(buf)+0x34);
        Call(0x6f8a30,{0,P(weak)});Check(!buf[13]);
        Check(Call(0x6f9170,{},{P(ref)})==P(buf));
        Call(Word(type+0x5c),{},{P(buf)});Call(Word(type+0x50),{},{0});
        bptest::ReleaseType(type);
    }
    static void Finish() {
        for (U f:{0x6f7b60,0x6f7b00}) {
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});tmp[0]=Word(type);
            Call(f,{0,P(tmp),0,0,P(tmp)},{0});Check(tmp[0]==0x131f4a4);
        }
        for (U f:{0x10a9b40,0x10a9ae0}) Call(f);
        command32::Finish();scripttask32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading,U p) {
        Bind(a,reading,P(vm.wrapper),Lookup(0x1530854));
        Bind(a,reading,u,Lookup(0x1541984));
        Bind(a,reading,sim,Lookup(0x153feb4));
        Bind(a,reading,command.Addr(),Lookup(0x1541ee4));
        Bind(a,reading,P(&result),Lookup(0x15483b0));
        Bind(a,reading,p,type);
    }
    U New() {
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        return ref[0];
    }
    void Save(FILE* file,U n) {
        U p=New();
        Word(p+0x1c)=u;Word(p+0x20)=sim;Word(p+0x24)=n%5;
        Word(p+0x28)=P(&result);Word(p+0x2c)=n%4;
        Word(p+0x70)=n&1?command.Addr():0;
        Check(!vm.Run(Setup(n).c_str()));
        scripttask32::Attach(vm,p+0x30,"current");
        Check(!vm.Run(registerMeta));
        if (n&2) {
            Call(0x46f8c0,{},{vm.Get(),P("payload")});
            Call(0x46f450,{0,p+0x74},{P(vm.wrapper),U(-1)});
            Call(0x426690,{},{vm.Get(),1});
        }
        bvser32::Writer a(file);
        Roots(a,false,p);
        switch (n%3) {
        case 0: a.Write(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+20),{},{P(&a),p,0,0});break;
        case 2: Call(0x6f8cb0,{p},{P(&a)});break;
        }
        Call(Word(type+0x50),{},{p});
        Check(!vm.Top());
    }
    void Load(FILE* file,U n) {
        U p=New();
        bvser32::Reader a(file);
        Roots(a,true,p);
        switch (n%3) {
        case 0: a.Read(type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(type+28),{},{P(&a),p,0,0});break;
        case 2: Call(0x6f8ca0,{p},{P(&a)});break;
        }
        Check(Word(p+0x1c)==u && Word(p+0x20)==sim && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==P(&result) && Word(p+0x2c)==n%4);
        Check(Word(p+0x70)==(n&1?command.Addr():0) && Word(p+0x68)==p+0x68 && !Word(p+0xb0));
        if (n&2) {
            for (auto name:{"current","payload"}) {
                Call(0xecf870,{},{vm.Get(),P(name)});
                Call(0x4267e0,{0,p+(name[0]=='c'?0x50:0x74)});
                Call(0x4709a0,{},{vm.Get(),U(-10002)});
            }
            Check(!vm.Run(Verify(n).c_str()));
            Check(int(Call(0x6f7ce0,{0,p}))==int(n%17)-4);
        } else Check(Word(p+0x50) && !Word(p+0x74));
        Call(Word(type+0x50),{},{p});
        Check(!vm.Top());
    }
};
} // namespace cmdscriptser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdscriptser::Cases<cmdscriptser::Original>(argc,argv,"cmdscriptser32.tmp");
}
