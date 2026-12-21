#include "projectile_world.h"
#include "entity_category.h"
#include "../weaponlua_fixture.h"

namespace projlaunch {
struct Original : OriginalWorld {
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),data[0x3d0/4]{},b=P(data),pose[0x84/4]{},p=P(pose);
    U attack[0xb0/4]{0x1367f84};
    U task[10]{},u=owner.Obj(),table[0xcc/4]{},vt=P(table);
    static U __thiscall Lookup(U,const char*) { static U blank[10]{}; return P(blank); }
    static U __thiscall Change(U,const void*) { return 0; }
    Original() {
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        category32::Category c{};
        c.Init();c.Add(3);c.Add(99);
        U value[5]{};
        Call(0x5cfae0,{0,P(vm.wrapper)},{P(value),P(&c)});
        c.Reset();
        blueprint32::Set(vm.Get(),value,"cat");blueprint32::Release(value);
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0xecd720,{},{vm.Get(),sim});
        blueprint32::Run(vm,basic);
        Call(0x4fb060,{},{w+0x10});
        Word(w+0x10)=0x137b050;
        scripttask32::Attach(vm,w+0x10,"weapon");
        Call(0x4fb060,{},{owner.Entity()});
        unit32::SetupEntity(owner.Entity(),true);
        scripttask32::Attach(vm,owner.Entity(),"unit");
        Word(owner.Entity()+0x14c)=1;
        Call(0x5aa410,{0,0,0,0,b+0x288});
        Word(w+0x44)=sim;Word(w+0x48)=b;Word(w+0x4c)=bp;Word(w+0x54)=u;
        Word(b+0x5c)=1;Word(bp+0x5c)=2;Word(b+0x84)=6;Word(b+0xc8)=Bits(180);
        Word(b+0x130)=1;Word(u+0x82c)=P(&p);Word(w+0x58)=P(task);
        Word(u+0x848)=P(attack);Word(P(attack)+0x40)=u;
        Word(w+0x74)=U(-1);Word(w+0x10c)=0x01000101;
        SetText(w+0xf0,"");SetText(w+0x180,"");
        Word(sim+0x8cc)=P(&vt);table[0xc8/4]=P(reinterpret_cast<void*>(Lookup));
        table[0x48/4]=P(reinterpret_cast<void*>(Change));
        Word(sim+0xb18)=U(-1);
        Call(0xb7f3f0,{sim+0x58});
        Call(0x7e5f70,{w+0x160});Call(0x7e5fc0,{w+0x170});
        Word(owner.Entity()+0x1a8)=armies[0];
    }
    ~Original() {
        Call(0x7e5f80,{0,0,0,0,w+0x160});
        Call(0x7e5fd0,{0,0,0,0,w+0x170});
        for (U off:{0xf0,0x180}) Call(0x4034a0,{0,w+off});
        Call(0x5a7c20,{b+0x288});
        Call(0x4fb400,{},{owner.Entity()});
        Call(0x4fb400,{},{w+0x10});
        blueprint32::Run(vm,"assert(weapon:BeenDestroyed())");
    }
    void Step(U i,const std::string& script) {
        Word(w+0x4c)=bp;
        task[9]=i%45;
        Word(w+0xa8)=Bits(float(i)/32);Word(w+0xac)=Bits(1+float(i%23)/4);
        Word(owner.Entity()+0xa8)=Bits(float(i%17));
        Word(sim+0xb18)=i%3 ? U(-1):0;
        *reinterpret_cast<unsigned char*>(u+0x9b2)=0;
        blueprint32::Run(vm,script);
        U count=(Word(w+0x168)-Word(w+0x164))/40;
        Show(count);
        for (U j=0;j<count;++j) {
            auto* c=reinterpret_cast<category32::Category*>(Word(w+0x164)+40*j);
            for (auto* p=c->begin;p<c->end;++p) Show(*p);
        }
        Poses(reinterpret_cast<void*>(w+0xa8),18);Show(Word(w+0x90));
        Show(Word(w+0x4c)==bp);
        auto q=sim+0xa68;
        Show((Word(q+8)-Word(q+4))/0x3c);
        for (U t=Word(q+4);t<Word(q+8);t+=0x3c) {
            std::printf(" {%s}",Text(t));Poses(reinterpret_cast<void*>(t+0x1c),4);
            Call(0x621850,{0,0,0,0,t});
        }
        if (Word(q+4)) Call(0x6219a0,{Word(q+4)});
        Word(q+4)=Word(q+8)=Word(q+12)=0;
        SampleOutput(Text(w+0xf0),Text(w+0x180),Word(w+0x7c),Word(w+0x10c)&255,Word(w+0x98),
                     Word(u+0x9b0)>>16&255,blueprint32::Result(vm).c_str());
    }
};
} // namespace projlaunch
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    Check(!taskcounts32::Count(0x7e71b0));
    entityclass::Prepare(true);
    unit32::RegisterUnits(false,true,false);
    category32::RegisterCategory();
    for (unsigned f:{0x1066540,0x106a3b0,0x106b300}) Call(f);
    using namespace spawn32;
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    for (U f:{0x10671e0,0x406860,0x10663a0,0x7dceb0}) Call(f);
    Call(0x107c4e0);
    for (U f=0x107c6c0;f<0x107c980;f+=16) Call(f);
    for (U f:{0x107c980,0x107fdf0}) Call(f);
    for (U p=Word(0x152933c);p;p=Word(p+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                    reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
    int rc=projlaunch::Run<projlaunch::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}