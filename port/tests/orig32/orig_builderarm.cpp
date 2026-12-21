#include "anipose.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "blueprint_types.h"
#include "../builderarm_fixture.h"

namespace builderarm {
using namespace bvser32;
static U base,arm;
struct Resource : scm32::Resource {
    Resource() { Check(Load("arm.scm")); }
    ~Resource() { Drop(); }
};
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Builder {
    U slots[20]{},table=P(slots);
    V target{};
    bool ready=true;
    Builder() {
        slots[17]=P(reinterpret_cast<void*>(Position));
        slots[18]=P(reinterpret_cast<void*>(Ready));
    }
    static V* __thiscall Position(U* self,V* out) {
        *out=*reinterpret_cast<V*>(self+1);
        return out;
    }
    static void __thiscall Ready(U* self,bool value) { *reinterpret_cast<bool*>(self+4)=value; }
};
struct Original {
    static void Init() {
        scripttask32::Setup();
        scm32::Prepare();
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,0xb661b0})
            Call(f);
        base=bptest::Describe(0x1549db8,0x80);
        arm=bptest::Describe(0x1542484,0xb8);
        Check(Call(0x706a30)==base && Call(0x70ce00)==arm);
        U ref[2]{},place[46]{};
        Check(Call(0x70e3d0,{},{P(ref)})==P(ref));
        Check(ref[0] && ref[1]==arm);
        Call(0x70e450,{},{ref[0]});
        Check(Call(0x70e470,{},{P(ref),P(place)})==P(ref));
        Check(ref[0]==P(place) && ref[1]==arm);
        Call(0x70e4d0,{},{P(place)});
        Call(0x70e450,{},{0});
        Call(0x65dc80,{},{P(ref),0});
        Check(!ref[0] && ref[1]==arm);
        Call(0x70d0c0,{0,0,0,0,P(place)});
        Call(0x70d470,{0,P(place)});
        Call(0x713170,{},{P(place)});
        Check(Call(0x706a50,{0,P(place)+16})==base);
        Call(0x706a70,{0,P(place)+16},{P(ref)});
        Check(ref[0]==P(place) && ref[1]==base);
        Call(0x70b660,{0,P(place)+16},{0});
    }
    static void Done() {
        for (U cleanup:{0x70cfb0,0x713120,0x638fb0}) {
            U t=cleanup==0x713120?base:arm;
            U copy[25]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(t);
            Call(Slot(t,9),{0,P(copy)});
            Call(t==arm?0x70cff0:0x713160);
            Call(cleanup,{0,0,0,0,P(copy)});
            Check(copy[0]==0x131f4a4);
        }
        bptest::ReleaseType(arm);
        bptest::ReleaseType(base);
        Call(0x10aa240);
        Call(0x10aa600);
        scripttask32::Finish();
    }

    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1},aim{pose};
    unit32::Unit actor;
    Builder builder;
    U sim[0xb70/4]{},controller[6]{pose.p,0,aim.p,0,P(controller)+16,P(controller)+16};
    U arms[3]{};

    void Configure(U k) {
        U obj=actor.Obj(),entity=actor.Entity();
        Call(0x795830,{obj});
        Word(obj)=0x13759e4;
        Call(0x4fb060,{},{entity});
        unit32::SetupEntity(entity,true);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(obj+0x1ac)=P(sim);
        Word(obj+0x82c)=P(controller);
        Word(obj+0x85c)=P(&builder.table);
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,init);
        scripttask32::Attach(vm,entity,"unit");
        U prototype[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577ce4,P(prototype)});
        Check(prototype[0]==P(vm.wrapper));
        Call(0x41f710,{0,P(prototype)});
        for (auto* name:{"disabled","missing"}) Call(0x6381f0,{},{entity,P(name)});
        for (U i=0;i<3;++i) {
            U yaw=i,pitch=i+1,bone=k%3==1?~0u:i+2;
            if (!i && k%3==2) pitch=bone=~0u;
            U a=arms[i]=Call(0xefe00e,{},{0xb8});
            Check(Call(0x70d1b0,{0,obj},{a,P(sim),yaw,pitch,bone})==a);
            Check(Word(a+0x80)==obj+4 && Call(0x706b20,{a})==P(controller) && Call(0x706b40,{a})==P(sim));
            Check(Call(0x706a00,{P(controller)})==mesh.skeleton);
            Check(Call(0x706a10,{P(controller)})==pose.p && Call(0x706a20,{P(controller)})==aim.p);
            Check(!builder.ready && Byte(a+0x78) && Word(a+0x30)==P(vm.wrapper));
            U ref[2]{};
            Call(0x70ce40,{0,a+16},{P(ref)});
            Check(ref[0]==a && ref[1]==arm);
            Print(Word(a+0x98));
            Show(Word(a+0x90));
            if (i==2) Check(Call(0x713270,{4},{a})==2);
            for (U b=Word(a+0x50);b!=Word(a+0x54);b+=8) { Show(Word(b)); Show(Word(b+4)); }
        }
        for (U i:{1,2,0,2}) {
            Call(0x7132f0,{0,arms[i]},{(k+i)%3});
            for (U p=controller[5];p!=P(controller)+16;p=Word(p+4))
                Show(p-0x44==arms[0]?0:p-0x44==arms[1]?1:2);
        }
        Call(0x70ce80,{arms[0],0,0,0,0,0,Bits(.5f)},{Bits(-.25f)});
        for (U j=0;j<5;++j) Show(pose32::Flags(pose32::Bone(pose.p,j)));
    }
    void Tick(V target,Limits input,bool dead) {
        U a=arms[0];
        builder.target=target;
        Byte(actor.Obj()+0x18d)=dead;
        Call(0x70d8f0,{0,0,0,0,a},{Bits(input.ymin),Bits(input.ymax),Bits(input.ystep),
                                  Bits(input.pmin),Bits(input.pmax),Bits(input.pstep)});
        for (U j=0;j<6;++j) Print(Word(a+0x98+j*4));
        V d{};
        Check(Call(0x70db50,{a,0,0,0,P(&target),P(&d)})==P(&d));
        Print(d);
        Call(0x70d9f0,{0,a});
        Show(Byte(a+4)); Show(Byte(a+0xb0)); Show(Byte(a+0x94)); Show(builder.ready);
        for (U f:{0x70ce60,0x70ce70}) {
            Regs r{a};
            call_orig(f,&r,nullptr,0);
            Print(r.xmm0);
        }
        for (U i=0;i<2;++i) {
            U bone=pose32::Bone(pose.p,i);
            scmtest::Words(reinterpret_cast<void*>(bone+28),16);
            Show(pose32::Flags(bone));
        }
    }
    void Finish() {
        blueprint32::Run(vm,"log=unit.log");
        Call(0x46f8c0,{},{vm.Get(),P("log")});
        std::printf("%s",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
        Call(0x70d160,{0,arms[0]},{1});
        Call(0x70e950,{0,arms[1]+16},{1});
        Call(0x795840,{0,actor.Obj()});
        Check(!Word(arms[2]+0x80));
        Call(0x70d9f0,{0,arms[2]});
        Call(0x70e450,{},{arms[2]});
        Check(controller[4]==P(controller)+16 && controller[5]==controller[4]);
        Call(0x4fb400,{},{actor.Entity()});
    }
};
} // namespace builderarm
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return builderarm::Cases<builderarm::Original>(argc>1?std::atoi(argv[1]):128);
}
