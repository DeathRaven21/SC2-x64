#include "weapon_script.h"
#include "unit_runtime.h"
#include "blueprint.h"
#include "../vendorweapon_fixture.h"

namespace vendorweapon {
using bvser32::Word;
using reftest::Text;
using weaponunit32::Weapon;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct ItemData {
    U base[0x60/4]{};
    Text label;
};
struct Rules {
    U* vt;
    U methods[49]{};
    ItemData items[5];
    static U __thiscall Find(Rules* r,const Text* id) {
        auto n=Item(reftest::Data(*id));
        return n<0 ? 0:P(r->items+n);
    }
    Rules():vt(methods) {
        methods[48]=P(reinterpret_cast<void*>(Find));
        for (U j=0;j<5;++j) items[j].label.assign(labels[j],std::strlen(labels[j]));
    }
};
struct Attacker {
    U* vt;
    U methods[41]{};
    Weapon* weapons=nullptr;
    U owner=0,count=0;
    static U __thiscall Count(Attacker* a) {
        std::printf("N%u",a->owner);
        return a->count;
    }
    static U __thiscall At(Attacker* a,U i) {
        Check(i<a->count);
        std::printf("A%u",i);
        return a->weapons[i].Obj();
    }
    static U __thiscall Find(Attacker* a,const Text* label) {
        auto n=Slot(a->owner,a->count,reftest::Data(*label));
        return n<0 ? 0:a->weapons[n].Obj();
    }
    static void __thiscall Wait(Attacker* a,U w,bool waiting) {
        for (U j=0;j<slots;++j) if (a->weapons[j].Obj()==w) {
            Waiting(a->owner*slots+j,waiting);
            return;
        }
        std::abort();
    }
    Attacker():vt(methods) {
        methods[6]=P(reinterpret_cast<void*>(Count));
        methods[7]=P(reinterpret_cast<void*>(At));
        methods[8]=P(reinterpret_cast<void*>(Find));
        methods[40]=P(reinterpret_cast<void*>(Wait));
    }
};
struct Catalog {
    U base[0x98/4]{};
    stats32::Vector<Text> costumes{},items{};
};
struct Members {
    U prev=P(this),next=P(this),first=P(values),end=first,cap=first+4*units,original=first;
    U values[units]{};
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},body[0x8b0/4]{};
    Catalog catalog;
    unit32::Unit store,actors[units];
    U vendor[2]{store.Obj(),P(&catalog)};
    Attacker attackers[units];
    Weapon weapons[limit];
    U tasks[limit][10]{},threads[limit]{},bp[limit][0x134/4]{};
    scripttask32::Stage stage;
    Members members;
    Original() {
        blueprint32::Run(vm,setup);
        Word(P(sim)+0x8cc)=P(&rules);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(store.Obj()+0x1ac)=P(sim);
        Word(store.Obj()+0x19c)=P(body);
        body[0x8a0/4]=1;
        for (U j=0;j<units;++j) {
            U actor=actors[j].Obj();
            Word(actor+0x198)=j+9;
            Word(actor+0x1ac)=P(sim);
            Word(actor+0x848)=P(attackers+j);
            attackers[j].owner=j;
            attackers[j].weapons=weapons+j*slots;
            members.values[j]=actor+8;
        }
        for (U j=0;j<limit;++j) {
            U w=weapons[j].Obj(),t=P(tasks[j]);
            Call(0x4fb060,{},{w+0x10});
            Word(w+0x10)=0x137b050;
            scripttask32::Attach(vm,w+0x10,("w"+std::to_string(j)).c_str());
            Word(w+0x44)=P(sim);
            Word(w+0x48)=P(bp[j]);
            Word(w+0x50)=P(attackers+j/slots);
            Word(w+0x54)=actors[j/slots].Obj();
            Word(w+0x58)=t;
            Check(Call(0x7dcc90,{0,0,0,0,0,w},{t})==t);
            threads[j]=Call(0x408e30,{0,0,0,0,t,P(stage.data)},{0});
        }
    }
    ~Original() {
        stage.Destroy();
        for (U j=0;j<limit;++j) {
            Call(0x7dcc40,{},{P(tasks[j])});
            Call(0x4fb400,{},{weapons[j].Obj()+0x10});
        }
        Check(!taskcounts32::Count(0x7e71b0));
    }
    void Play(const Trial& q) {
        Text names[10];
        for (U j=0;j<q.items.size();++j) names[j].assign(q.items[j].c_str(),q.items[j].size());
        catalog.items={0,names,names+q.items.size(),names+10};
        members.end=members.first+4*q.Count();
        for (U j=0;j<units;++j) {
            attackers[j].count=q.Weapons(j);
            Byte(actors[j].Obj()+0x9b2)=0;
        }
        for (U j=0;j<limit;++j) {
            Byte(weapons[j].Obj()+0x10c)=q.Enabled(j);
            Byte(P(bp[j])+0x130)=q.Manual(j);
            Call(0x408250,{P(tasks[j]),0},{0});
            Word(threads[j]+0x14)=3;
            if (q.Sleeping(j)) Call(0x4087f0,{threads[j]});
        }
        auto used=Call(0x7da780,{P(vendor),0,0,0,0,P(&members)})&255;
        std::printf(" %u [%s] ",used,blueprint32::Result(vm).c_str());
        blueprint32::Run(vm,"result=''");
        for (auto& actor:actors) std::printf("%u",U(Byte(actor.Obj()+0x9b2)));
        for (U j=0;j<limit;++j)
            State(Byte(weapons[j].Obj()+0x10c),Byte(threads[j]+0x18),Word(threads[j]+0x14));
        for (bool waiting:{false,true}) {
            std::putchar('/');
            U head=stage.Head(waiting);
            for (U node=Word(head);node!=head;node=Word(node))
                for (U j=0;j<limit;++j) if (threads[j]==node) std::printf("%u",j);
        }
    }
};
} // namespace vendorweapon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=vendorweapon::Run<vendorweapon::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
