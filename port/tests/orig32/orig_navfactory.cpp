#include "navcontrol.h"
#include "script_task.h"
#include "../navfactory_fixture.h"

namespace navfactory {
using bvser32::Slot;
struct Host {
    U* vt;
    U methods[48]{},brain[0xf4/4]{};
    scripttask32::Stage stage;
    static U __thiscall GetBrain(Host* host) { Log(0xc2);return P(host->brain); }
    static U __thiscall IsHuman(Host*) { return 0; }
    Host():vt(methods) {
        methods[7]=P(reinterpret_cast<void*>(GetBrain));methods[47]=methods[2]=P(reinterpret_cast<void*>(IsHuman));
        Word(P(brain)+0xdc)=P(stage.data);
    }
};
struct Driver : Original {
    script32::State vm;
    U L=vm.Get();
    Host army;
    U p=0;
    int tasks=taskcounts32::Count(0x409980),navs=taskcounts32::Count(0x664920);
    int scripts=taskcounts32::Count(0x4fbff0),threads=taskcounts32::Count(0x409ab0);
    Driver(OriginalEngine& e,const Case& d):Original(e,d) {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Check(!vm.Run(d.Module().c_str()));
        Word(u+0x1b0)=P(&army);Word(e.s+0x8dc)=P(vm.wrapper);
        Word(u+0x358)=8;Word(u+0x35c)=5;
        Word(a+0xc2)=0;Byte(a+0x40)=3;
    }
    void Count() {
        Log(taskcounts32::Count(0x409980)-tasks);Log(taskcounts32::Count(0x664920)-navs);
        Log(taskcounts32::Count(0x4fbff0)-scripts);Log(taskcounts32::Count(0x409ab0)-threads);
        Log(army.stage.data[0]==army.stage.Head(false));Log(army.stage.data[2]==army.stage.Head(true));
    }
    void Blank(const Case& d) {
        U ring[2]{},link[2]{P(ring),P(ring)};
        ring[0]=ring[1]=P(link);
        Call(0x65f740,{P(link)});
        Check(ring[0]==P(ring) && ring[1]==P(ring) && link[0]==P(link) && link[1]==P(link));
        U base[0x64/4]{};
        Call(0x6603f0,{},{P(base)});
        Count();
        U self=P(base)+(d.destroy==1?0xc:d.destroy==2?0x24:0);
        Call(Slot(self,d.destroy==2?2:0),{0,self},{0});
        U raw[0x88/4]{};
        U object=Call(d.blank?0x662210:0x661450,{0,0,0,0,P(raw)});
        Check(object==P(raw) && !Word(object+0x58) && !Word(object+0x18) && !Word(object+0x64));Count();
        Call(Slot(object,0),{0,object},{0});
    }
    void Make(const Case& d) {
        p=Call(d.air?0x6626a0:0x662650,{},{u});
        Word(u+0x858)=p;
        Check(p && Call(Slot(p,1),{0,p})==u);
        Call(Slot(p,0x64/4),{0,p});Log(Call(Slot(p,0x68/4),{0,p}));
        Call(0xecf870,{},{L,P("current")});
        Call(Slot(p,0x6c/4),{0,p},{P(vm.wrapper)});
        Call(0x4709a0,{},{L,U(-10002)});
        Status();
    }
    void Status() {
        Call(0x46f8c0,{},{L,P("status")});
        Check(!Call(0xececf0,{},{L,0,1,0}));
        std::printf("%s ",reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});
    }
    void Move(const Case& d) { Log(Call(Slot(p,3),{0,p},{P(&d.point),1})&255); }
    void Show() {
        Log(Word(p+0x60));Log(Word(p+0x18)!=0);Log(Byte(p+0x20));
        Log(Flag(0x40));Log(Get(0x28));Log(vm.Top());
        Raw(&Word(p+(air?0x78:0x6c)),3);Raw(&Word(p+0x5c),1);
    }
    void Tick() { army.stage.Tick(); }
    void Stop() { army.stage.Destroy(); }
    void Wait() { Call(0x4087f0,{Word(p+0x18)}); }
    void Drop(const Case& d) {
        Word(u+0x858)=0;
        U self=p+(d.destroy==1?0xc:d.destroy==2?0x24:0);
        Call(Slot(self,d.destroy==2?2:0),{0,self},{1});p=0;
    }
};
} // namespace navfactory
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    nav32::Redirect();spatial32::Prepare();
    for (navcontrol::U init:{0x10671e0,0x106c0c0,0x106c0a0,0x106e400,0x106e430}) Call(init);
    int rc=navfactory::Run<navcontrol::OriginalEngine,navfactory::Driver>(argc,argv);
    scripttask32::Finish();
    return rc;
}
