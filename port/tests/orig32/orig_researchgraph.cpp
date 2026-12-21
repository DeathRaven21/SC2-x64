#include "research_archive.h"
#include "research_queue.h"
#include "../researchgraph_fixture.h"

namespace researchgraph {
using namespace research32;
using namespace bvser32;
static U dbType,qType,dispType,scriptType,stageType;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original : Root {
    U stage=sim+0x994;
    Original() {
        Call(0x408d00,{stage});
        Run(vm,table);
    }
    ~Original() { Call(0x408d40,{},{stage}); }
    static void Register() {
        RegisterArchive();
        for (U f:{0x407fc0,0x408320,0x4083b0,0x408860,0x408a30,0x409050,0x408bb0,0x40a1e0,
                  0x10816c0,0x10816e0,0x1081700,0x1081740,0x1081a10,0x1081a30,0x1081a50,
                  0x1081a80,0x1081ac0,0x1081b00,0x1081b20,0x1081bd0,0x1081c10,0x1081c50,
                  0x1081c70,0x1081ca0,0x1081cc0,0x1081d00,0x1081d20,0xb661b0}) Call(f);
        dbType=Lookup(0x155d310);
        stageType=Lookup(0x151d28c);
        qType=bptest::Describe(0x1558ea4,0x28);
        dispType=bptest::Describe(0x1560060,0x48);
        scriptType=bptest::Describe(0x1560530,0xb0);
        bptest::Describe(0x156008c,0x30);
        Check(Word(qType+16)==0x8c0510 && Word(qType+20)==0x8c07b0 && Word(qType+24)==0x8c06e0);
        Check(Word(dispType+20)==0x8bf1a0 && Word(scriptType+20)==0x8c2600);
    }
    static void Finish() {
        Check(!taskcounts32::Count(0x8b8960) && !taskcounts32::Count(0x8bf420));
        Call(0x8bf0c0);
        Call(0x8c0800);
        for (U f:{0x10b3eb0,0x10b3d30,0x10b3af0,0x10b3ac0,0x10b3a90,0x10b39d0,0x10b39a0,
                  0x109bc10,0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    }
    template<class Archive> void Prepare(Archive& a,bool reading) {
        Bind(a,reading);
        Bind(a,reading,stage,stageType);
    }
    U NewQueue() {
        U q=Call(0xefe00e,{},{0x28});
        Check(Call(0x80b010,{},{q,army})==q);
        return q;
    }
    void Drop(U db,U q,U disp) {
        Call(0x8c1000,{},{q});
        if (disp) Call(0x8bf690,{},{disp});
        Call(0x408ec0,{0,stage});
        Check(Word(stage)==stage && Word(stage+8)==stage+8);
        Clear(db);
        Check(!taskcounts32::Count(0x8b8960) && !taskcounts32::Count(0x8bf420));
    }
    static U Head(U q) { return Call(0x8bff40,{q,0}); }
    U MakeStack(U q,const Sample& s) {
        U disp=Call(0xefe00e,{},{0x48});
        Check(Call(0x8bee80,{0,0,0,0,disp})==disp);
        Word(disp+0x1c)=army;
        Word(disp+0x20)=sim;
        Word(disp+0x24)=s.Value(2);
        Word(disp+0x2c)=s.Value(3);
        Byte(disp+0x40)=!!(s.index&1);
        Word(disp+0x44)=q;
        if (s.Active()) {
            auto& link=*reinterpret_cast<Ring*>(disp+0x38);
            link.Subscribe(*reinterpret_cast<Ring*>(q));
            U thread=Call(0x408e30,{0,0,0,0,disp,stage},{0});
            U child=Call(0xefe00e,{},{0xb0});
            Check(Call(0x8c1a40,{},{child})==child);
            Call(0x408780,{child,thread},{1});
            Word(thread+0x14)=s.index%19;
            if (s.Waiting()) Call(0x4087f0,{thread});
            Word(child+0x1c)=army;
            Word(child+0x20)=sim;
            Word(child+0x24)=s.Mode()-6;
            Word(child+0x28)=disp+0x2c;
            Word(child+0x2c)=s.Value(4);
            U c=Word(child+0x70)=Head(q);
            reinterpret_cast<Ring*>(child+0x68)->Subscribe(*reinterpret_cast<Ring*>(c+0x34));
            auto name=s.Name();
            Call(0x405770,{0,child+0x74},{P(name.data()),U(name.size())});
            if (s.index&4) Get(P(vm.wrapper),reinterpret_cast<U*>(child+0x90),"data");
            Word(child+0xa4)=s.Value(5);
            Word(child+0xac)=s.Value(0);
        }
        return disp;
    }
    static void Put(U w,U p,U type) {
        U ref[]{p,type},owner[2]{};
        Call(0xb66e90,{0,0,0,0,0,w},{P(ref),2,P(owner)});
    }
    static U Take(U r,U type) {
        U owner[2]{};
        U info=Call(0xb66610,{},{r,P(owner)});
        Check(info && Word(info+4)==type && Word(info));
        Word(info+16)=2;
        return Word(info);
    }
    void Write(FILE* file,const Sample& s) {
        U db=NewDB(),q=NewQueue(),mode=s.Mode();
        for (U j=0;j<s.Count();++j) {
            U c=Call(0xefe00e,{},{0x60});
            Check(Call(0x8b75c0,{},{c})==c);
            Word(c+0x3c)=sim;
            Word(c+0x40)=50-j;
            Word(c+0x44)=s.Value(j);
            Word(c+0x48)=0;
            Add(db,50-j,c);
            Call(0x8b7900,{0,~0u,q+12},{c,army});
        }
        Word(q+0x1c)=s.index&1;
        Word(q+0x20)=s.Value(1);
        Byte(q+0x24)=0;
        U disp=s.HasThread()?MakeStack(q,s):0;
        Writer a(file);
        Prepare(a,false);
        U w=P(&a);
        if (s.DbFirst()) Put(w,db,dbType);
        if (!mode || mode>=6) Put(w,q,qType);
        else if (mode==1) a.Write(qType,reinterpret_cast<void*>(q));
        else {
            U out[2]{0,1};
            if (mode==2) Call(0x8c0510,{},{w,q,0,0,P(out)});
            else Call(mode==3 ? 0x8c05c0:mode==4 ? 0x8c0600:0x8c0fc0,{0,0,0,0,0,w},{q,P(out)});
            Check(out[0]==1 && out[1]);
            if (mode==2) Call(0x8c07b0,{},{w,q,0,0});
            else if (mode==3) Call(0x8c1600,{0,0,0,0,0,w},{q});
            else Call(0x8c1070,{q,0,0,0,0,w});
        }
        if (s.Legacy()) Call(0x8bf1a0,{},{w,disp,0,0});
        if (s.Active()) {
            Put(w,disp,dispType);
            a.Write(stageType,reinterpret_cast<void*>(stage));
        }
        if (!s.DbFirst()) Put(w,db,dbType);
        U ref[2]{},owner[2]{};
        Check(Call(0x8c1030,{q,0,0,0,P(ref)})==P(ref) && ref[0]==q && ref[1]==qType);
        if (disp) {
            Check(Call(0x8bf6c0,{disp,0,0,0,P(ref)})==P(ref) && ref[0]==disp && ref[1]==dispType);
            Check(Call(0x8c3e60,{disp+0x2c,0,0,0,P(ref)})==P(ref) &&
                  ref[0]==disp+0x2c && ref[1]==Lookup(0x15606a0));
        }
        for (U live:{U(s.Active()),0u}) {
            U c=live?Head(q):0,child=live?Word(Word(disp+12)+16):0;
            Check(Call(0x8bfc30,{P(owner),live?q:0},{w})==w);
            Check(Call(0x8c10e0,{P(owner),live?disp+0x34:0},{w})==w);
            Check(Call(0x8c41f0,{P(owner),live?disp+0x2c:0},{w})==w);
            Check(Call(0x8ba160,{P(owner),child?child+0x64:0},{w})==w);
            Check(Call(0x8ba1a0,{P(&c),P(owner)},{w})==w);
            Call(0x8ba720,{P(&c),P(owner),0,0,0,w});
        }
        Call(0x8c1810,{},{w,q,P(owner)});
        Drop(db,q,disp);
    }
    void Read(FILE* file,const Sample& s) {
        Reader a(file);
        Prepare(a,true);
        U r=P(&a),mode=s.Mode(),db=0,q=0,disp=0;
        if (s.DbFirst()) db=Take(r,dbType);
        if (!mode || mode>=6) q=Take(r,qType);
        else if (mode==1) {
            q=NewQueue();
            Byte(q+0x24)=0;
            a.Read(qType,reinterpret_cast<void*>(q));
        } else {
            U out[6]{0,0,0,0,0,1};
            if (mode==2) Call(0x8c06e0,{},{r,0,0,P(out)});
            else Call(0x8c0700,{0,0,0,0,r},{P(out)});
            q=out[0];
            Check(q && out[1]==qType && out[4]==1 && out[5]);
            Byte(q+0x24)=0;
            if (mode==2) Call(0x8c07a0,{},{r,q,0,0});
            else Call(mode==3 ? 0x8c1540:0x8c1060,{r,0,0,0,0,q});
        }
        if (s.Legacy()) {
            U out[6]{0,0,0,0,0,1};
            Call(0x8bf0f0,{},{r,0,0,P(out)});
            disp=out[0];
            Check(disp && out[1]==dispType && out[4]==1 && out[5]);
            Call(0x8bf180,{},{r,disp,0,0});
        }
        if (s.Active()) {
            disp=Take(r,dispType);
            a.Read(stageType,reinterpret_cast<void*>(stage));
        }
        if (!s.DbFirst()) db=Take(r,dbType);
        Word(sim+0x9d4)=db;
        Check(Word(q+8)==army && Word(q+0x20)==s.Value(1));
        Check(Word(db+12)==s.Count() && Call(0x8bfc90,{0,q})==s.Count());
        Show(Word(q+0x1c));Show(Word(q+0x20));Show(Byte(q+0x24));Show(Word(db+12));
        for (U j=0;j<s.Count();++j) {
            U c=Call(0x8bff40,{q,j});
            U id=Word(c+0x40);
            Check(Word(c+0x44)==s.Value(j) && Call(0x8bc4b0,{0,0,0,0,db},{id})==c);
            Show(id);Show(Word(c+0x44));
        }
        U it=0,end=0;
        Check((Call(0x8c0f00,{q})&255)==U(!s.HasThread()));
        Call(0x8c0f20,{P(&it),Word(q+4)});
        Call(0x8c0f20,{P(&end),q});
        Check(Call(0x8c0f50,{P(&it),0,P(&end)})==U(s.HasThread()));
        if (s.HasThread()) {
            Check(Call(0x8c0f40,{P(&it)})==disp+0x34);
            Call(0x8c0f30,{P(&it)});
            Check(!Call(0x8c0f50,{P(&it),0,P(&end)}));
            U thread=Word(disp+12);
            Check(Word(disp+0x1c)==army && Word(disp+0x20)==sim && Word(disp+0x44)==q);
            Check(thread && Word(thread+12)==stage && Word(q+4)==disp+0x38);
            Show(Word(disp+0x24));Show(Word(disp+0x2c));Show(Byte(disp+0x40));
            Show(Word(thread+0x14));Show(Byte(thread+0x18));
            if (s.Active()) {
                U c=Head(q),child=Word(thread+0x10);
                Check(Word(child)==0x1384cdc && Word(child+0x10)==disp && Word(child+0x28)==disp+0x2c);
                Check(Word(child+0x70)==c && Word(c+0x38)==child+0x68 && !Word(child+0xa8));
                auto* name=reinterpret_cast<reftest::Text*>(child+0x74);
                Check(std::string(reftest::Data(*name),name->size)==s.Name());
                Show(Word(child+0x24));Show(Word(child+0x2c));Show(Word(child+0xa4));Show(Word(child+0xac));
                Show(!!Word(child+0x90));
                if (s.index&4) {
                    blueprint32::Set(vm.Get(),reinterpret_cast<U*>(child+0x90),"loaded");
                    Run(vm,checkTable);
                }
                Call(0x8b7ac0,{c});
                Check(!Word(child+0x24) && !Word(thread+0x14) && !Byte(thread+0x18));
            }
        }
        U owner[2]{},out{};
        for (U live:{U(s.Active()),0u}) {
            U c=live?Head(q):0,child=live?Word(Word(disp+12)+16):0;
            Check(Call(0x8bfab0,{P(owner),r,0,0,0,P(&out)})==r && out==(live?q:0));
            Check(Call(0x8c1080,{P(owner),0,0,0,r,P(&out)})==r && out==(live?disp+0x34:0));
            Check(Call(0x8c3ed0,{P(owner),r,0,0,0,P(&out)})==r && out==(live?disp+0x2c:0));
            Check(Call(0x8ba100,{P(owner),0,0,0,r,P(&out)})==r && out==(child?child+0x64:0));
            Check(Call(0x8ba190,{P(owner),r,0,0,0,P(&out)})==r && out==c);
            Check(Call(0x8ba190,{P(owner),r,0,0,0,P(&out)})==r && out==c);
        }
        a.Read(Lookup(0x1560354),reinterpret_cast<void*>(q));
        Drop(db,q,disp);
    }
};
} // namespace researchgraph

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return researchgraph::Cases<researchgraph::Original>(
        argc>1 ? std::atoi(argv[1]):256,"researchgraph32.tmp");
}
