#include "projectile_world.h"
#include "entity_category.h"
#include "height_map.h"
#include "../collisionbeam_fixture.h"

namespace projlaunch {
struct Original final : OriginalWorld {
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),data[0x3d0/4]{},b=P(data),children[4]{};
    terrain32::Map ground{32,32};
    U mapInfo[0x1578/4]{P(&ground)};
    unit32::Unit targets[2];
    U shapes[2][8]{};
    bool bodies=false;
    U effectMethods[19]{},effects[2][0x44/4]{},managerMethods[16]{},manager=P(managerMethods);
    static void __thiscall Parameter(U effect,U slot,float value) {
        Show(Word(effect+0x40));Show(slot);Show(Bits(value));
    }
    static void __thiscall Destroy(U,U effect) { Show(Word(effect+0x40)); }
    Original() {
        // The catch by reference resumes at the false-return cleanup path.
        U info=Word(Word(0x7e85f6)+1),block=Word(info+16),entry=Word(block+16);
        Check(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
        Check(Word(entry)==8 && !std::strcmp(reinterpret_cast<const char*>(Word(entry+4)+8),".?AVruntime_error@std@@"));
        Check(Word(entry+12)==0x7e87f6 && Word(0x7e8801)==0x7e87bc);
        ground.Fill({0,0,33,33},0);
        Word(sim+0x8d0)=P(mapInfo);
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0xecd720,{},{vm.Get(),sim});
        blueprint32::Run(vm,beamSetup);
        // Keep the original RTTI pointer at vtable[-1] for the Lua object cast.
        std::memcpy(effectMethods,reinterpret_cast<void*>(0x136dcd0),sizeof effectMethods);
        effectMethods[13]=P(reinterpret_cast<void*>(Parameter));
        managerMethods[15]=P(reinterpret_cast<void*>(Destroy));
        Word(sim+0x8c8)=P(&manager);
        for (U j=0;j<2;++j) {
            U p=P(effects[j]);
            Call(0x4fb060,{},{p});
            Word(p)=P(effectMethods+1);
            Word(p+0x40)=j+1;
            scripttask32::Attach(vm,p,j?"replacement":"primary");
        }
        Call(0x4fb060,{},{w+0x10});
        Word(w+0x10)=0x137b050;
        scripttask32::Attach(vm,w+0x10,"weapon");
        auto unit=owner.Entity();
        Call(0x4fb060,{},{unit});
        unit32::SetupEntity(unit,true);
        scripttask32::Attach(vm,unit,"unit");
        Word(unit+0x1a8)=armies[0];
        Word(unit+0x1e0)=Word(unit+0x1e4)=P(children);
        Word(unit+0x1e8)=P(children+4);
        Word(w+0x44)=sim;Word(w+0x48)=b;Word(w+0x54)=owner.Obj();Word(w+0x74)=U(-1);
    }
    ~Original() {
        if (bodies) for (auto& target:targets) {
            space.Remove(target.Entity());
            Call(0x4fb400,{},{target.Entity()});
        }
        Call(0x4fb400,{},{owner.Entity()});
        Call(0x4fb400,{},{w+0x10});
        for (auto& effect:effects) {
            Check(!effect[1]);
            Call(0x4fb400,{},{P(effect)});
        }
    }
    void Step(const BeamPlan& d) {
        Call(0x411510,{d.seed,0,P(stream)});
        Word(b+0xe0)=Bits(d.maximum);
        Word(w+0xc4)=Bits(d.range);
        U unit=owner.Entity();
        std::memcpy(reinterpret_cast<void*>(unit+0x98),d.rotation,16);
        std::memcpy(reinterpret_cast<void*>(unit+0xa8),d.origin,12);
        std::memcpy(reinterpret_cast<void*>(unit+0x1ac),reinterpret_cast<void*>(unit+0x98),28);
        if ((bodies=d.Obstacles())) {
            *reinterpret_cast<unsigned char*>(b+0x125)=d.Penetrate();
            *reinterpret_cast<unsigned char*>(b+0x12a)=1;
            for (U i=0;i<2;++i) {
                U e=targets[i].Entity();
                Call(0x4fb060,{},{e});
                unit32::SetupEntity(e,true);
                scripttask32::Attach(vm,e,i?"second":"first");
                Word(e+0x1d8)=2;
                Word(e+0x1d4)=P(shapes[i]);
                Word(e+0x14c)=1;
                space.Add(e,0x100);
                auto sphere=d.Body(i);
                gpg::Vector3 r{sphere.radius,sphere.radius,sphere.radius},zero{};
                gpg::AxisAlignedBox area{sphere.center-r,sphere.center+r};
                Call(0x531110,{0,P(&sphere),P(&zero)},{P(shapes[i])});
                space.Update(e,&sphere.center,&area);
            }
        }
        blueprint32::Run(vm,d.script);
        Check(children[0]!=0);
        U e=children[0];
        Check(Word(e)==0x13713b4 && Word(e+0x2e4)==w+0x14 && Word(e+0x1ec)==unit+4);
        U id=Word(e+0x190);
        Show(id);
        for (U off:{0x1f4,0x1f8,0x2d4,0x2ec,0x2f0,0x2f4}) Show(Word(e+off));
        Show(Word(e+0x2f8)&255);Show(Word(e+0x2f8)>>8&255);
        std::memcpy(reinterpret_cast<void*>(e+0x98),reinterpret_cast<void*>(unit+0x98),28);
        Word(e+0x2d8)=Bits(d.range);
        for (int bone:{-2,-1,0,1,2}) {
            U world[7]{},local[7]{};
            Call(0x758940,{0,e},{P(world),U(bone)});
            Call(0x758a30,{0,e},{P(local),U(bone)});
            Poses(world,7);Poses(local,7);
        }
        for (int i=0;i<8;++i) {
            Show(Call(0x758f70,{0,e}));
            Show(Word(e+0x2ec));Show(Word(e+0x2d8));
        }
        // Sample the entire traced segment for repeated, penetrating and
        // spread rays, including the no-contact sky or ground fallback.
        blueprint32::Run(vm,d.probe);
        int savedTop=vm.Top();
        U hits[4]{};
        for (float spread:{0.f,float(d.index%4)+.25f,0.f}) {
            Call(0x7e0020,{},{w,P(hits),Bits(d.origin[0]),Bits(d.origin[1]),Bits(d.origin[2]),
                    0,0,Bits(1.f),Bits(spread)});
            Show((hits[2]-hits[1])/0x58);
            Show((hits[3]-hits[1])/0x58);
        }
        for (U h=hits[1];h!=hits[2];h+=0x58) {
            Show(Word(h));
            U entity=Word(h+0x24);
            Show(!entity?0:entity==targets[0].Entity()+4?1:2);
            Poses(reinterpret_cast<void*>(h+0x2c),11);
        }
        Call(0x75aa10,{0,0,0,0,P(hits)});
        Check(vm.Top()==savedTop);
        Show(stream[624]);
        std::printf(" [%s]",blueprint32::Result(vm).c_str());
        U fx=Word(e+0x2dc);
        Show(fx?Word(fx-4+0x40):0);
        Call(0x758fd0,{0,e});
        Check(!Word(e+0x2dc) && Find(id)==e);
        Call(0x76ce40,{},{db});
        Call(0x408ec0,{0,stage});
        Check(!Find(id) && Word(head)==head);
    }
};
} // namespace projlaunch

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    Check(!taskcounts32::Count(0x7e71b0));
    Check(!taskcounts32::Count(0x75abd0));
    entityclass::Prepare(true);
    unit32::RegisterUnits(false,true,false);
    using namespace spawn32;
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x406860,0x10663a0,0x7dceb0,0x75b5d0,0x1080980,0x1077dd0,0xb661b0,
              0x10783e0,0x1077d70,0x1077d90,0x1077ea0,0x1077eb0,0x1077ec0,0x1077ed0,
              0x1077ee0,0x1077ef0,0x10805d0}) Call(f);
    for (U p=Word(0x152933c);p;p=Word(p+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                    reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
    int rc=projlaunch::BeamCases<projlaunch::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
