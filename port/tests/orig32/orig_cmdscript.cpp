#include "script_task.h"
#include "unit_runtime.h"
#include "commandtask.h"
#include "../cmdscript_fixture.h"

namespace cmdscript {
using bvser32::Word;
static void __cdecl Log(const char* msg,...) {
    Check(!std::strcmp(msg,"Can't find task %s, using ScriptTask directly"));
}
struct Original {
    script32::State vm;
    unit32::Unit unit;
    unit32::Entity target;
    U db[22]{},top[6]{},node[6]{};
    U sim[0xb70/4]{},s=P(sim),bp[0x940/4]{0x135aef0};
    U u=unit.Obj(),queue[12]{},entry[2]{},command[0x180/4]{},c=P(command);
    U stage[5]{},thread[7]{},task=0;
    command32::Task parent{};
    Original() {
        for (U f:{0x107fdf0,0x6f8fb0,0x1074160,0x10741c0,0x10741d0,0x10741e0,0x10741f0}) Call(f);
        for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        if (vm.Run(source.c_str())) {
            std::fprintf(stderr,"%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
            std::abort();
        }
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        scripttask32::Attach(vm,u+8,"unit");
        Word(s+0x8dc)=P(vm.wrapper);Word(Word(vm.Get())+0x22c)=s;
        Word(s+0x9cc)=P(db);db[1]=P(top);db[2]=1;
        top[0]=top[1]=top[2]=P(node);top[5]=0x101;
        node[0]=node[1]=node[2]=P(top);node[3]=139;node[4]=target.Obj();node[5]=1;
        Word(target.Obj()+0x190)=139;
        Word(target.Obj()+0xa8)=Bits(26.75f);Word(target.Obj()+0xac)=Bits(2);Word(target.Obj()+0xb0)=Bits(31.5f);
        Word(P(bp)+0xdc)=0x10403;
        Word(u+0x19c)=P(bp);Word(u+0x198)=1;Word(u+0x1ac)=s;
        Word(u+0x75c)=P(queue);queue[4]=P(entry);queue[5]=P(entry)+8;
        entry[0]=c+4;Word(c+0x34)=Word(c+0x38)=c+0x34;
        Call(0x408d00,{P(stage)});Call(0x4084e0,{0,0,0,0,0,P(stage)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(&parent),u,s,0});
    }
    ~Original() {
        parent.Drop();Call(0x408570,{},{P(thread)});
        Call(0x4fb400,{},{u+8});Word(Word(vm.Get())+0x22c)=0;
    }
    void Start(const std::string& code) {
        Check(!vm.Run(code.c_str()));
        U data=c+0x168;
        Call(0x46f8c0,{},{vm.Get(),P("data")});
        Call(0x46f450,{0,data},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Word(c+0x98)=30;Word(u+0x738)=~0u;
        task=Call(0x6d3f30,{},{P(&parent),u,c});
        Call(0x41f710,{0,data});
        Check(task && Word(task)==0x136a2dc && thread[4]==task && Word(task+0x70)==c);
        Check(Word(c+0x34)==task+0x68 && Word(c+0x38)==task+0x68);
        U ref[2]{};Call(0x6f73e0,{0,task+0x30},{P(ref)});
        Check(ref[0]==task && ref[1]==Call(0x6f73a0));
        Show(parent.result);
        std::printf("%s ",reinterpret_cast<const char*>(Word(task+0xb4)<16?task+0xa0:Word(task+0xa0)));
    }
    int Tick() {
        int result=int(Call(0x6f7ce0,{0,task}));
        Show(result);Show(parent.result);Show(Word(task+0x24));
        U child=thread[4];
        Show(child!=task);
        if (child==task) return result;
        Check(Word(child)==0x1369d9c && Word(child+0x54)==task && !Word(child+0x60));
        Show(Word(child+0x58));Show(Word(child+0x5c));Show(Word(child+0x70));
        Call(Word(Word(child)),{0,child},{1});Check(thread[4]==task);
        return result;
    }
    void Notify(bool waiting) {
        Word(task+0x24)=13;thread[5]=7;
        if (waiting) Call(0x4087f0,{P(thread)});
        Call(0x7f4820,{c});
        Show(Word(task+0x24));Show(thread[5]);Show(thread[6]&255);
        Call(0x6f7a10,{task,0,3});Show(parent.result);
        Check(thread[4]==task);
    }
    void Fault() {
        // The original catches an MSVC exception. Check its continuation without
        // trying to unwind through the compact offline loader.
        Start("beginCase(0)");
        Check(Call(0x6f7d64)==0x6f7d6a);
        Call(0x6f7a20,{0,task},{1});Check(thread[4]==P(&parent));
    }
    void Drop() {
        Call(0x6f7a20,{0,task},{1});Check(thread[4]==P(&parent));
        Check(Word(c+0x34)==c+0x34 && Word(c+0x38)==c+0x34);
        Show(parent.result);Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("log")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace cmdscript
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    unit32::RegisterUnits(false,false);
    for (unsigned f:{0x1066630,0x10671e0,0x1098040,0x1098090,0x1098220,
                     0x1071d00,0x1071d20,0x1071d60,0x7f2c80,0x6be7d0,0x1074140,0x1074180,0xb661b0}) Call(f);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(cmdscript::Log));
    int result=cmdscript::Run<cmdscript::Original>(argc,argv);
    for (unsigned f:{0x10a9b40,0x10a9ae0}) Call(f);
    command32::Finish();scripttask32::Finish();return result;
}
