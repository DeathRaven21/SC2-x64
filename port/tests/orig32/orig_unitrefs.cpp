#include "unit_references.h"
#include "pointer_slot.h"
#include "script_task.h"
#include "../unitrefs_fixture.h"

namespace unitrefs {
using namespace bvser32;
struct Original {
    alignas(8) U blips[4][0x768/4]{},players[2][0xe0/4]{};
    U blip=0,player=0,ptr=0,list=0,weak=0;
    U slots[6]{},data=P(slots),link[2]{};
    Original() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        Call(0x10756e0);
        unit32::RegisterReferences();
        Call(0xb661b0);
        blip=bptest::Describe(0x1544cf8,0x768);
        player=bptest::Describe(0x154b0fc,0xe0);
        list=bptest::Describe(0x1551d48,16);
        weak=bptest::Describe(0x1551ef0,8);
        ptr=bptest::Describe(0x1544d7c,4);
        Check(Call(0x67a7a0)==blip && Call(0x7169c0)==player);
        for (auto& b:blips) {
            b[0]=0x136715c;
            bptest::CheckObject(P(b),blip);
        }
        for (auto& p:players) {
            p[0]=0x136be1c;
            p[4]=0x136be2c;
            U ref[2]{},s=P(p+4);
            Check(Call(Slot(s,0),{0,s})==player);
            Call(Slot(s,1),{0,s},{P(ref)});
            Check(ref[0]==P(p) && ref[1]==player);
        }
        bptest::TestPointerSlot(ptr,blip,blips,0x685e20,0x685e30,0x6898b0);
        Reset();
    }
    ~Original() {
        for (U t:{blip,player,list,weak,ptr}) bptest::ReleaseType(t);
        for (U f:{0x67af80,0x716c60}) {
            U v[26]{};
            Call(0xb5cb00,{0,P(v)});
            Call(f,{0,0,0,0,P(v)});
            Check(v[0]==0x131f4a4);
        }
        Call(0x67afc0);
        Call(0x716ca0);
        unit32::FinishReferences();
        Call(0x10aa600);
        scripttask32::Finish();
    }
    void Bind(U a,bool reading) {
        auto bind=[&](U p,U t) {
            U ref[]{p,t};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        };
        for (auto& b:blips) bind(P(b),blip);
        for (auto& p:players) bind(P(p),player);
    }
    U Get(U n) { return n==4?0:P(blips+n); }
    void Resize(U count) {
        U idx=Call(Slot(list,6),{0,list});
        Call(Slot(idx,2),{0,idx},{data,count});
    }
    void Reset() {
        if (slots[0]) {
            Resize(0);
            if (slots[0]!=data+16) Call(0xefe003,{},{slots[0]});
        }
        slots[0]=slots[1]=slots[3]=data+16;
        slots[2]=data+24;
        Call(0x71eaf0,{P(link),0});
        for (auto& p:players) Check(!p[5]);
    }
    void Values(const Data& d) {
        U idx=list+100,ref[2]{};
        Check(Call(Slot(idx,1),{0,idx},{data})==d.Count());
        bptest::Lexical(list,data);
        for (U j=0;j<d.Count();++j) {
            Call(Slot(idx,0),{0,idx},{P(ref),data,j});
            Check(ref[0]==slots[0]+j*4 && ref[1]==ptr && Word(ref[0])==Get(d.Index(j)));
        }
        idx=Call(Slot(weak,7),{0,weak});
        Check(idx && idx==Call(Slot(weak,6),{0,weak}));
        Check(Call(Slot(idx,1),{0,idx},{P(link)})==U(d.Player()!=2));
        U p=d.Player()==2?0:P(players+d.Player());
        Call(Slot(idx,0),{0,idx},{P(ref),P(link),0});
        Check(link[0]==(p?p+20:0) && ref[0]==p && ref[1]==player);
        reftest::Text result;
        U weakRef[]{P(link),weak};
        Call(Slot(weak,4),{0,weak},{P(&result),P(weakRef)});
        std::string text(reftest::Data(result),result.size);
        Check(p ? (text.front()=='[' && text.back()==']'):text=="NULL");
    }
    void Save(FILE* f,U i) {
        Data d{i};
        Resize(d.Count());
        for (U j=0;j<d.Count();++j) Word(slots[0]+4*j)=Get(d.Index(j));
        Call(0x71eaf0,{P(link),d.Player()==2?0:P(players+d.Player())});
        Values(d);
        Writer a(f);
        Bind(P(&a),false);
        a.Write(list,slots);
        a.Write(weak,link);
        U owner[2]{};
        Check(Call(0x689990,{P(owner),Get(d.Index(1))},{P(&a)})==P(&a));
        U p=d.Player()==2?0:P(players+d.Player());
        if (i%3==1) Check(Call(0x7a72e0,{P(&p),P(owner)},{P(&a)})==P(&a));
        else if (i%3==2) Check(Call(0x7a98d0,{P(owner),p},{P(&a)})==P(&a));
        else Call(0x7a7c10,{P(&p),P(owner),0,0,0,P(&a)});
        Reset();
    }
    void Load(FILE* f,U i) {
        Data d{i};
        Call(0x71eaf0,{P(link),P(players)});
        Reader a(f);
        Bind(P(&a),true);
        a.Read(list,slots);
        a.Read(weak,link);
        U owner[2]{},borrowed=0;
        Call(0x689930,{P(owner),0,0,0,P(&a),P(&borrowed)});
        Check(borrowed==Get(d.Index(1)));
        U player=0;
        if (i&1) Check(Call(0x7a72d0,{P(owner),P(&a),0,0,0,P(&player)})==P(&a));
        else Call(0x7a7c00,{P(owner),0,0,0,P(&a),P(&player)});
        Check(player==(d.Player()==2?0:P(players+d.Player())));
        Values(d);
        Reset();
    }
};
} // namespace unitrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return entityser::Run<unitrefs::Original>(argc>1?std::atoi(argv[1]):512);
}
