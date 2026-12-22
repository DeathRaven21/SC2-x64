#include "frontend_scene.h"
#include "blueprint.h"
#include "../optionslua_fixture.h"

namespace optionslua {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f6d10;
struct Original {
    script32::State vm;
    frontend32::Scene layout;
    U record[52]{};
    Original() {
        frontend32::Prepare();
        Check(Call(0xc5e2a0)==self);
        Word(self+0x18)=layout.Address();
        HookJump(0xc638c0,reinterpret_cast<void*>(Show));
        for (U f:{0x1066560,0xc65f70,0xc660c0}) Call(f);
        for (U p=Word(0x1528298);p;p=Word(p+16))
            std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        blueprint32::Run(vm,script);
        Byte(0x18ca540)=Byte(0x18f60b0)=0;
        Word(self+0x20)=P(record);
        Word(self+0x24)=Word(self+0x28)=P(record+52);
        Call(0xc5e1a0,{},{P(record)});
        stats32::Init(*reinterpret_cast<stats32::Text*>(record+1),name);
        record[8]=1;
        for (int n:choices) {
            U choice[16]{};
            stats32::Init(*reinterpret_cast<stats32::Text*>(choice),"");
            stats32::Init(*reinterpret_cast<stats32::Text*>(choice+7),"");
            choice[14]=n;
            Call(0xc661c0,{0,P(choice),0,0,0,P(record)+0xbc});
            Call(0xc61530,{},{P(choice)});
        }
        blueprint32::Get(P(vm.wrapper),record+35,"update");
    }
    ~Original() {
        Call(0xc61390,{},{P(record)});
        Word(self+0x20)=Word(self+0x24)=Word(self+0x28)=0;
        Call(0xc5e350);
    }
    std::string Eval(int i,const std::string& code) {
        layout.Reset(false,false);
        Byte(0x18f3d14)=i%3==2;
        Byte(P(record))=0;
        blueprint32::Run(vm,code);
        std::printf(" %d%d/%d",int(layout.Visible()),int(Byte(P(record))),int(record[18]));
        return blueprint32::Result(vm);
    }
};
} // namespace optionslua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return optionslua::Run<optionslua::Original>(argc,argv);
}
