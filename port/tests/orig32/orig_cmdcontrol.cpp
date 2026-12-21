#include "unit_types.h"
#include "command_queue.h"
#include "script_task.h"
#include "../cmdcontrol_fixture.h"

namespace cmdcontrol {
using bvser32::Word;
inline unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
inline void String(U p,const char* s) {
    U n=std::strlen(s);
    Check(n<16);std::memcpy(reinterpret_cast<void*>(p+4),s,n+1);
    Word(p+20)=n;Word(p+24)=15;
}
static U starts;
static U __cdecl Start(U parent,U unit,U sim,U cmd) {
    Check(!parent && unit && Word(unit+0x1ac)==sim && Word(cmd+0x98)==45);
    ++starts;return 0;
}
struct Original {
    const Data& d;
    script32::State vm;
    unit32::Unit actor;
    cmdlist32::Command command;
    U u=actor.Obj(),cmd=command.Addr();
    static void Init() {
        taskcounts32::Prepare();bvser32::Redirect();
        for (U f:{0xb5ec70,0x409980,0x409ab0,0x653f00,0x65b6d0,0x4fbff0,0x7f6240}) Call(f);
        unit32::Register();Call(0x1069950);Call(0x1069ef0);
        for (U f:{0x1066240,0x10662a0,0x10662b0,0x107a100,0xb661b0}) Call(f);
        HookJump(0x6b2ea0,reinterpret_cast<void*>(Start));
    }
    explicit Original(const Data& input):d(input) {
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,d.Script().c_str());
        Word(cmd+0x98)=d.kind==2?45:d.kind==1?43:35;
    }
    U Issue() { return Call(0x6d3f30,{},{0,u,cmd}); }
    void Run() {
        if (!d.kind) {
            Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
            scripttask32::Attach(vm,u+8,"actor");
            Byte(u+0x363)=d.pause;
            Word(u+0x738)=d.caps;Word(u+0x73c)=d.toggles;
            Check(!Issue());
            Call(0x799060,{0,0,0,0,u},{U(bool(Byte(u+0x363))!=d.again)});
            Show(Byte(u+0x363));Show(Byte(u+0x364));Show(Byte(u+0x18e));
            Call(0x46f8c0,{},{vm.Get(),P("log")});
            Name(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
            Call(0x426690,{},{vm.Get(),1});
            Call(0x4fb400,{},{u+8});
        } else {
            Call(0x46f8c0,{},{vm.Get(),P("data")});
            Call(0x46f450,{0,cmd+0x168},{P(vm.wrapper),U(-1)});
            Call(0x426690,{},{vm.Get(),1});
            if (d.kind==1) {
                U t=Issue();
                Check(t && Word(t+0x30)==u);
                Show(Word(t+0x44));Show(Byte(t+0x48));Show(Byte(t+0x49));
                for (U p=Word(t+0x38);p!=Word(t+0x3c);p+=28)
                    Name(reinterpret_cast<const char*>(Word(p+24)<16?p+4:Word(p+4)));
                Call(0x6da700,{},{t});
            } else Ability();
            Call(0x41f710,{0,cmd+0x168});
        }
        Check(vm.Top()==0);
    }
    void Ability() {
        U abilities[3][0x38/4]{},bp[3][0x300/4]{},cond[2][8]{};
        U army[0x204/4]{},sim[0xb70/4]{},task[12]{},thread[7]{};
        Word(u+0x1ac)=P(sim);Word(u+0x1b0)=P(army);
        Byte(u+0x18c)=d.building;
        Byte(P(army)+0x196)=d.blocked;Word(P(army)+0x1f4)=d.noRush;
        Word(u+0x304)=d.mode==7;
        Word(u+0x318)=U(d.states);Word(u+0x31c)=U(d.states>>32);
        std::memcpy(reinterpret_cast<void*>(u+0x330),&d.progress,4);
        task[2]=d.mode==18?P(&d):0;task[3]=P(thread);thread[5]=43;
        U count=0;
        if (d.mode>=9 && d.mode<=12) { cond[0][0]=2;count=1; }
        if (d.mode>=13 && d.mode<=16) { cond[0][0]=1;cond[1][0]=3;cond[1][7]=1<<20;count=2; }
        Word(u+0x5b8)=P(abilities);Word(u+0x5bc)=P(abilities+3);
        for (U i=0;i<3;++i) {
            U b=P(bp+i),info=P(abilities+i);
            String(b+0x64,d.Id(i));String(b+8,d.escape?"escapepod":"first");
            Byte(b+0x2c7)=d.bypass;Word(b+0x2a4)=d.CommandType();
            Word(b+0x2a8)=0x3f000000;Word(b+0x2b0)=0x3f800000;
            Word(b+0xc8)=P(cond);Word(b+0xcc)=P(cond+count);
            Word(info)=0x1361d10;Word(info+4)=b;Word(info+8)=~0u;
            Word(info+12)=d.mode==20?0:~0u;Word(info+16)=d.mode==21;
            Byte(info+20)=d.enabled;Byte(info+21)=d.mode==17 || d.mode==18;
            String(info+24,d.Slot(i));Word(info+52)=P(task);
        }
        U id[7]{},slot[7]{};
        String(P(id),d.Id(d.selector%3));String(P(slot),d.Slot(d.selector%3));
        for (auto info:{Call(0x6b0190,{0,0,0,0,u,d.selector%5}),Call(0x7993c0,{0,0,0,0,u},{P(id)}),
                        Call(0x799470,{0,0,0,0,0,u},{P(slot)})})
            Show(info?(info-P(abilities))/0x38+1:0);
        Show(Call(0x794990,{0,u},{32,0}));
        starts=0;Check(!Issue());Show(starts);Show(thread[5]);
    }
};
} // namespace cmdcontrol
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    int result=cmdcontrol::Cases<cmdcontrol::Original>(argc,argv);
    for (unsigned f:{0x10ae3c0,0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}
