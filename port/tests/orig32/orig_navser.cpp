#include "navigator_reflect.h"
#include "command_list.h"
#include "navcontrol.h"
#include "../navser_fixture.h"

namespace navser {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
using bvser32::Writer;
using bvser32::Reader;
using nav32::Byte;
using cmdlist32::Bind;
static U iface,impl,land,airType,listener;

struct Object {
    script32::State vm;
    U L=vm.Get(),p,type;
    U link[3]{0,P(link)+4,P(link)+4};
    explicit Object(const Case& d) :type(d.air?airType:land) {
        U out[6]{0,0,0,0,0,1};
        if (d.index&32) Call(d.air?0x6624c0:0x6616b0,{0,0,0,0,0,P(out)});
        else Call(d.air?0x6624b0:0x6616a0,{},{0,0,0,P(out)});
        Check(out[0] && out[1]==type && out[4]==1 && out[5]==1);
        p=out[0];
        U alias[2]{};
        Call(0x660240,{0,p+0x24},{P(alias)});
        Check(alias[0]==p && alias[1]==impl && Call(0x660220,{0,p+0x24})==impl);
        U dynamicRef[2]{};
        Check(Call(d.air?0x664f80:0x664ea0,{p,0,0,0,P(dynamicRef)})==P(dynamicRef));
        Check(dynamicRef[0]==p && dynamicRef[1]==type);
        if (d.live) {
            U binding=Word(0x1528288);
            Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
            Check(!vm.Run(d.Init().c_str()));
            scripttask32::Attach(vm,p+0x24,"current");
            Check(!vm.Run(d.Name()));
        }
    }
    template<class A> void Roots(A& a,bool reading,navcontrol::Original& t) {
        Bind(a,reading,P(vm.wrapper),Lookup(0x1530854));
        Bind(a,reading,t.u,Lookup(0x1541984));
        Bind(a,reading,t.tgt,Lookup(0x1543018));
        Bind(a,reading,P(link),listener);
    }
    ~Object() { Call(Word(type+0x50),{},{p});Check(!vm.Top()); }
};
struct Original {
    navcontrol::OriginalEngine engine;
    static void Init() {
        navigator32::Register();
        spatial32::Prepare();nav32::Redirect();
        HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
        for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x106e430}) Call(f);
        iface=bptest::Describe(0x1542f8c,0xc);
        impl=bptest::Describe(0x1542fac,0x64);
        land=bptest::Describe(0x1542fd0,0x80);
        airType=bptest::Describe(0x1542ff4,0x88);
        listener=Lookup(0x1543070);
        Word(Call(0x664920)+0x24)++;
        Call(0x664330);
        Check(!taskcounts32::Count(0x664920));
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x664920) && !taskcounts32::Count(0x409980));
        for (U t:{airType,land,impl,iface}) bptest::ReleaseType(t);
        Check(Call(0x660020)==0x18d6ae8 && Word(0x18d6ae8)==0x18d6ae8);
        navigator32::Finish();
    }
    void Save(FILE* file,U n) {
        Case d(n);
        navcontrol::Original t(engine,d);
        Object obj(d);
        U p=obj.p;
        Word(p+0x58)=t.u;Word(p+0x5c)=d.sync;Word(p+0x60)=d.status;
        if (d.tracked) Call(0x664000,{p+0x64,t.tgt});
        std::memcpy(&Word(p+0x6c),&d.point,12);
        if (d.air) {
            std::memcpy(&Word(p+0x78),&d.old,12);
            Byte(p+0x84)=bool(n&64);
        } else { Word(p+0x78)=d.cell;Word(p+0x7c)=n%11; }
        Writer w(file);
        obj.Roots(w,false,t);
        if (d.direct) Call(d.air?0x6625a0:0x661750,{},{P(&w),p,0,0});
        else w.Write(obj.type,reinterpret_cast<void*>(p));
        U ref[]{n&64?P(obj.link):0,listener};
        Call(0xb66e90,{0,0,0,0,0,P(&w)},{P(ref),1,0});
    }
    void Load(FILE* file,U n) {
        Case d(n);
        navcontrol::Original t(engine,d);
        if (!d.active) Word(t.u+0x768)=0;
        Word(t.u+0x358)=8;Word(t.u+0x35c)=5;t.Set(0xc2,0);
        Object obj(d);
        U p=obj.p;
        Reader r(file);
        obj.Roots(r,true,t);
        if (d.direct) Call(d.air?0x662590:0x661740,{},{P(&r),p,0,0});
        else r.Read(obj.type,reinterpret_cast<void*>(p));
        U result=~0u;
        Check(Call(0x6651d0,{0,0,0,0,P(&r),P(&result)})==P(&r));
        Check(result==(n&64?P(obj.link):0));
        U ref[]{t.u,Lookup(0x1541984)};
        Check(Call(0x665920,{},{P(ref)})==t.unit.Entity());
        Check(Word(p+0x58)==t.u && Word(p+0x5c)==d.sync);
        Check(Word(p+0x64)==(d.tracked?t.tgt+4:0));
        if (d.live) {
            Call(0xecf870,{},{obj.L,P("copy")});
            Call(0x660620,{0,p},{P(obj.vm.wrapper)});
            Call(0x4709a0,{},{obj.L,U(-10002)});
            Check(!obj.vm.Run(d.Verify()));
        }
        Log(Word(p+0x60));
        navcontrol::Raw(&Word(p+0x6c),d.air?6:5);
        if (d.air) Log(Byte(p+0x84));
        Log(t.Get(0x28));Log(t.Flag(0xa0));
    }
};
} // namespace navser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdmoveser::Cases<navser::Original>(argc,argv,"navser32.tmp");
}
