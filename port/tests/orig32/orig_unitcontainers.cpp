#include "unit_containers.h"
#include "pointer_slot.h"
#include "../unitcontainers_fixture.h"

namespace unitcontainers {
using namespace bvser32;
struct Original {
    unit32::Unit actor;
    unit32::Entity entities[4];
    U records[4][4]{},u=actor.Obj(),v=u+0x8c8,m=u+0x86c;
    U weak=0,list=0,armor=0,ptr=0,entity=0,damage=0;
    FILE* seed=std::tmpfile();
    Original() {
        Redirect();
        unit32::RegisterUnits();
        Call(0xb5ea60);
        unit32::RegisterRecords();
        unit32::RegisterContainers();
        Call(0xb661b0);
        entity=Lookup(0x1543018);
        damage=Lookup(0x1551c4c);
        weak=bptest::Describe(0x1551d08,16);
        armor=bptest::Describe(0x1551d80,12);
        list=bptest::Describe(0x1551e88,16);
        ptr=bptest::Describe(0x1551ce0,4);
        Check(seed && entity && damage && Call(0x7a29d0,{},{v})==v);
        U root=Word(m+4)=Call(0x5167b0);
        *reinterpret_cast<unsigned char*>(root+0x2d)=1;
        Word(root)=Word(root+4)=Word(root+8)=root;
        bptest::TestPointerSlot(ptr,damage,records,0x7a5590,0x7a55a0,0x7a9780);
        VectorOps();
    }
    ~Original() {
        U root=Word(m+4);
        Call(0x5182b0,{0,m},{Word(root+4)});
        Call(0xbbc8a0,{},{root});
        for (U t:{weak,armor,list,ptr}) bptest::ReleaseType(t);
        unit32::FinishContainers();
        unit32::FinishRecords();
        std::fclose(seed);
    }
    void VectorOps() {
        U b[4]{},slot=0,it=0,source=P(records);
        Check(Call(0x7a4d40)==0x3fffffff);
        Call(0x7a4110,{0,0,0,0,3,P(b)});
        Check(Call(0x7a3ff0,{P(b)})==3);
        Call(0x7a4070,{0,0,P(&source),0,0,P(b)},{P(&it),b[1]});
        Check(it==b[1] && Word(it)==source);
        Call(0x7a4010,{P(&slot)},{source});
        Check(slot==source);
        slot=0;
        Call(0x7acd50,{P(&slot),P(&source)});
        Check(slot==source);
        Call(0x7a4c50,{0,P(b)},{16});
        Check(Call(0x7a3ff0,{P(b)})==16 && Word(b[1])==source);
        Call(0x7a41c0,{},{P(&slot)});
        for (U f:{0x7a41d0,0x7a41e0,0x7acd60}) Call(f);
        Call(0x7a4160,{0,0,0,0,P(b)});
    }
    void Bind(U a,bool reading) {
        auto bind=[&](U p,U type) {
            U ref[]{p,type};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        };
        for (auto& e:entities) bind(e.Obj(),entity);
        for (auto& r:records) bind(P(r),damage);
    }
    void Resize(U t,U p,U n) {
        U idx=Call(Slot(t,6),{0,t});
        Call(Slot(idx,2),{0,idx},{p,n});
    }
    void ClearWeak() {
        Resize(weak,v,0);
        if (Word(v)!=v+16) Call(0xefe003,{},{Word(v)});
        Call(0x7a29d0,{},{v});
        for (auto& e:entities) Check(!Word(e.Obj()+4));
    }
    void CheckData(const Data& d,U b) {
        auto expected=d.Seed(nullptr);
        Check(Word(m+8)==expected.size());
        U node=Word(Word(m+4));
        for (const auto& pair:expected) {
            const auto& key=*reinterpret_cast<const reftest::Text*>(node+12);
            Check(std::string(reftest::Data(key),key.size)==pair.first);
            Check(*reinterpret_cast<float*>(node+40)==pair.second);
            Call(0x518870,{0,0,P(&node)});
        }
        Check(node==Word(m+4));
        U w=weak+100,l=list+100,ref[2]{},begin=0,end=0;
        Call(0x7a2ab0,{P(&begin),b}); Call(0x7a2ac0,{P(&end),b});
        Check(Call(Slot(w,1),{0,w},{v})==d.Weak() && Call(Slot(l,1),{0,l},{b})==d.Damage());
        Check(begin==Word(b+4) && end==begin+4*d.Damage() && Call(0x7a2b20,{0,b})==d.Damage());
        Check(Call(0x7a3ff0,{b})>=d.Damage());
        for (U j=0;j<d.Weak();++j) {
            Call(Slot(w,0),{0,w},{P(ref),v,j});
            Check(ref[0]==Word(v)+j*8 && ref[1]==Lookup(0x15430ac));
            Check(Word(ref[0])==(d.Index(j)==4?0:entities[d.Index(j)].Obj()+4));
        }
        for (U j=0;j<d.Damage();++j) {
            Call(Slot(l,0),{0,l},{P(ref),b,j});
            Check(ref[0]==begin+j*4 && ref[1]==ptr);
            Check(Call(j&1?0x7a2b30:0x7a4d50,{b,0,j})==ref[0]);
            Check(Word(ref[0])==(d.Index(j)==4?0:P(records+d.Index(j))));
        }
        bptest::Lexical(weak,v); bptest::Lexical(armor,m); bptest::Lexical(list,b);
    }
    void Save(FILE* f,U i) {
        Data d{i};
        d.Seed(seed);
        {
            Reader input(seed);
            Call(0x7a45c0,{},{P(&input),m,1,0});
        }
        U b[4]{};
        Call(0x7a2a70,{P(b)});
        if (i%2) Call(0x7a4be0,{v,d.Weak()});
        Resize(weak,v,d.Weak());
        Resize(list,P(b),d.Damage());
        for (U j=0;j<d.Weak();++j) Call(0x664000,{Word(v)+j*8,d.Index(j)==4?0:entities[d.Index(j)].Obj()});
        for (U j=0;j<d.Damage();++j) Word(b[1]+j*4)=d.Index(j)==4?0:P(records+d.Index(j));
        CheckData(d,P(b));
        Writer a(f);
        Bind(P(&a),false);
        a.Write(weak,reinterpret_cast<void*>(v));
        a.Write(armor,reinterpret_cast<void*>(m));
        a.Write(list,b);
        U owner[2]{},borrowed=d.Index(0)==4?0:P(records+d.Index(0));
        if (i%2) Call(0x7a7be0,{P(&borrowed),P(owner),0,0,0,P(&a)});
        else Check(Call(0x7a9830,{P(owner),borrowed},{P(&a)})==P(&a));
        ClearWeak();
        Call(0x7a2a80,{0,0,0,0,P(b)});
    }
    void Load(FILE* f,U i) {
        Data d{i};
        U b[4]{};
        Call(i&1?0x7a2ad0:0x7a4020,{7,0,P(b)});
        Reader a(f);
        Bind(P(&a),true);
        a.Read(weak,reinterpret_cast<void*>(v));
        a.Read(armor,reinterpret_cast<void*>(m));
        a.Read(list,b);
        U owner[2]{},borrowed=0;
        Call(i%2?0x7a7bd0:0x7a97d0,{P(owner),0,0,0,P(&a),P(&borrowed)});
        Check(borrowed==(d.Index(0)==4?0:P(records+d.Index(0))));
        CheckData(d,P(b));
        Resize(list,P(b),0);
        Call(0x7a4160,{0,0,0,0,P(b)});
        ClearWeak();
    }
};
} // namespace unitcontainers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<unitcontainers::Original>(argc>1?std::atoi(argv[1]):512);
}
