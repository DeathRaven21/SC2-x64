#include "unit_runtime.h"
#include "unit_command.h"
#include "command_list.h"
#include "taskcounts.h"
#include "../vendorcostume_fixture.h"

namespace vendorcostume {
using bvser32::Word;
using reftest::Text;
template<class T> using Vector=stats32::Vector<T>;
struct Entry {
    Text name;
    Vector<Text> required{},excluded{},buffs{};
};
struct SetData {
    U base[0x60/4]{};
    Vector<Entry> entries{};
};
struct ItemData {
    U base[0x60/4]{};
    Text set;
};
static_assert(sizeof(Entry)==0x4c && offsetof(ItemData,set)==0x60);
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits=0;
    ItemData items[6];
    SetData sets[3];
    Entry entries[3];
    Text red,blue,block;
    static U __thiscall FindItem(Rules* r,const Text* id) {
        auto n=Item(reftest::Data(*id));
        return n<0 ? 0:P(r->items+n);
    }
    static U __thiscall FindSet(Rules* r,const Text* id) {
        auto n=Set(reftest::Data(*id));
        return n<0 ? 0:P(r->sets+n);
    }
    static U __thiscall Lookup(Rules* r,const char* name) {
        r->bits=BitsFor(name);
        return P(r->category);
    }
    Rules():vt(methods) {
        methods[45]=P(reinterpret_cast<void*>(FindSet));
        methods[47]=P(reinterpret_cast<void*>(FindItem));
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
        for (U j=0;j<6;++j) items[j].set.assign(setNames[j],std::strlen(setNames[j]));
        red.assign("RED",3);blue.assign("BLUE",4);block.assign("BLOCK",5);
        entries[0].required={0,&red,&red+1,&red+1};
        entries[0].excluded={0,&block,&block+1,&block+1};
        entries[1].required={0,&blue,&blue+1,&blue+1};
        entries[2].required={0,&block,&block+1,&block+1};
        sets[0].entries={0,entries,entries+1,entries+1};
        sets[1].entries={0,entries+1,entries+3,entries+3};
    }
};
struct Members {
    U prev=P(this),next=P(this),first=P(units),end=first,cap=first+limit*4,original=first;
    U units[limit]{};
};
struct Dispatch {
    U* vt;
    U index=0;
    static void __thiscall Wake(Dispatch* d) { std::printf("W%u;",d->index); }
    Dispatch() {
        static U methods[]{0,P(reinterpret_cast<void*>(Wake))};
        vt=methods;
    }
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},db[0xcd0/4]{};
    unit32::Unit store,actors[limit];
    U managers[limit]{},blueprints[limit][0x60/4]{};
    cmdlist32::Immediate queues[limit];
    Members members;
    Dispatch wakes[limit];
    Original() {
        Word(P(sim)+0x8cc)=P(&rules);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(P(sim)+0x9d0)=P(db);
        Word(P(sim)+0xae8)=Word(P(sim)+0xaec)=P(sim)+0xae8;
        Call(0xb7f3f0,{P(sim)+0x58});
        Check(Call(0x7eb8f0,{},{P(db),P(sim)})==P(db));
        Word(store.Obj()+0x1ac)=P(sim);
        Word(0x18ca52c)=P(sim);
    }
    ~Original() {
        Call(0x7eb9a0,{},{P(db)});
        Word(0x18ca52c)=0;
    }
    void Play(const Trial& t) {
        for (U j=0;j<t.Count();++j) {
            U u=actors[j].Obj();
            Word(u+0x198)=t.Id(j);
            Word(u+0x1ac)=P(sim);
            Word(u+0x19c)=P(blueprints[j]);
            blueprints[j][0x5c/4]=32+j;
            managers[j]=queues[j].unit=u;
            if (t.Costumes(j)) Word(u+0x840)=P(managers+j);
            wakes[j].index=j;Word(u+0x854)=P(wakes+j);
            if (t.Queue(j)) Word(u+0x764)=P(queues+j);
            Word(members.end)=u+8;
            members.end+=4;
        }
        Text names[10];
        for (U j=0;j<t.items.size();++j) names[j].assign(t.items[j].c_str(),t.items[j].size());
        Vector<Text> items{0,names,names+t.items.size(),names+10};
        U vendor[2]{store.Obj(),0};
        auto used=Call(0x7da920,{},{P(vendor),P(&members),P(&items)})&255;
        std::printf(" %u/%u ",used,db[3]);
        U c=0;
        for (auto& q:queues) {
            auto n=q.values.Size();
            std::printf("%u",n);
            if (n) { Check(!c || c==q.values.At(0));c=q.values.At(0); }
        }
        if (c) {
            std::printf(" %u ",Word(c+0x98));
            for (U p=Word(c+0x100);p!=Word(c+0x104);p+=4) std::printf("%u,",Word(Word(p)+0x190));
            if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
            blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"issued");
            blueprint32::Run(vm,summary);
            std::printf(" %s",blueprint32::Result(vm).c_str());
            Call(0x7f3070,{0,c},{1});
        }
        Check(!db[3]);
    }
};
} // namespace vendorcostume
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned fn:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0,0x107cb20,0x107cb40,
                      0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(fn);
    int result=vendorcostume::Run<vendorcostume::Original>(argc,argv);
    Call(0x109bca0);Call(0x109bc40);Call(0x109bbb0);
    return result;
}
