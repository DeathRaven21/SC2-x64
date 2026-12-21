#include "recon_db.h"
#include "../recondb_fixture.h"

namespace recondb {
using namespace bvser32;
static U dbType,armyType;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    reconkey32::References refs;
    U sim=0x1381b24,heights[3]{0,25,17},map=P(heights),grids[3][9]{};

    static void Register() {
        recondb32::Register();
        dbType=bptest::Describe(0x1544d58,0x100);
        armyType=Lookup(0x1558c08);
        Require(Call(0x682130,{0,0x18d79cc})==dbType);
        Require(Call(0x68b330)==Lookup(0x1544e60) && Call(0x68b350)==Lookup(0x1544e08));
        Require(Lookup(0x1539198) && Lookup(0x1533ab4));
    }
    static void Finish() { recondb32::Finish(); }
    Original() { for (U n=0;n<3;++n) Call(0x53b890,{},{P(grids[n]),P(&map),1u<<n}); }
    ~Original() {
        for (auto& grid:grids) Call(0x53cdf0,{0,0,0,0,P(grid)});
        Require(!Word(refs.Source(1)) && !Word(refs.Source(2)));
    }
    U Grid(U id) { return id ? P(grids[id-1]):0; }
    U Create(U army,const Sample& d) {
        Word(army+0x268)=P(&sim);
        if (d.HasInfluence()) {
            U p=Word(army+0x2b8)=Call(0xefe00e,{},{48});
            Call(0x82ce90,{},{p});
            Word(p)=army; Word(p+16)=8;
        }
        U p=Word(army+0x270)=Call(0xefe00e,{},{0x100});
        Require(Call(0x67cea0,{},{p})==p);
        return p;
    }
    void Fill(U a,U p,const Sample& d) {
        for (U j=0;j<d.Count();++j) refs.Add(p,d.Id(j),d.Owner(j),d.Contact(j));
        U t=Lookup(0x1544e08),idx=Call(Slot(t,6),{0,t});
        for (U k=0;k<2;++k) {
            U list=p+16+16*k;
            Call(Slot(idx,2),{0,idx},{list,d.Size()+k});
            for (U j=0;j<d.Size()+k;++j) Word(Word(list+4)+j*4)=refs.Contact(d.Contact(j+k));
        }
        Word(p+0x30)=a;
        Word(p+0x34)=d.HasMap()?P(&map):0;
        Word(p+0x38)=P(&sim);
        Word(p+0x3c)=Word(a+0x2b8);
        for (U k=0;k<8;++k) {
            Word(p+0x40+k*8)=Grid(d.Grid(k));
            if (d.ArmyFrame() && k<4) Word(a+0x48+k*8)=Grid(d.Grid(k));
        }
        Byte(p+0xf8)=d.Fog();
        for (U k=0;k<3;++k) {
            U out[3]{};
            Call(0x404650,{0,0,0,0,d.Bit(k),P(out)},{p+0x88+k*40});
        }
    }
    void Bind(U x,U a,const Sample& d,bool read) {
        refs.Bind(x,read);
        U roots[][2]{{P(&sim),Lookup(0x153feb4)},{P(&map),Lookup(0x1533ab4)},
                     {a,armyType},{Word(a+0x2b8),Lookup(0x1544f00)}};
        for (auto& ref:roots) {
            if (!ref[0] || (d.ArmyFrame() && ref[1]==roots[3][1])) continue;
            if (read) Call(0xb668c0,{0,0,0,0,0,x},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,x});
        }
    }
    void Extra(U x,U p,bool read) {
        U owner[2]{};
        if (read) {
            Call(0x68b1d0,{0,0,0,0,x},{p+4,P(owner)});
            Call(0x68b240,{0,0,0,0,x},{p+16,P(owner)});
            Call(0x68b2b0,{P(owner),0,0,0,x,p+0x3c});
            Call(0x68b2e0,{P(owner),p+0x40},{x});
        } else {
            Call(0x68b200,{},{x,p+4,P(owner)});
            Call(0x68b270,{},{x,p+16,P(owner)});
            Call(0x68b2c0,{p+0x3c,P(owner),0,0,0,x});
            Call(0x68b2f0,{p+0x40,P(owner),0,0,0,x});
        }
    }
    void Write(FILE* file,U i) {
        Sample d(i);
        armyserde32::Army army;
        U p=Create(army.p,d);
        Fill(army.p,p,d);
        Writer a(file);
        Bind(P(&a),army.p,d,false);
        if (d.ArmyFrame()) a.Write(armyType,army.words);
        else if (d.Direct()) Call(0x67f9c0,{},{P(&a),p,U(d.Version()),0});
        else a.Write(dbType,reinterpret_cast<void*>(p));
        if (d.ExtraFields()) Extra(P(&a),p,false);
        else Require(Call(0x68b5b0,{0,Word(p+0x3c)},{P(&a)})==P(&a));
    }
    void Read(FILE* file,U i) {
        Sample d(i);
        armyserde32::Army army;
        U p=d.ArmyFrame() ? 0:Create(army.p,d);
        Reader a(file);
        Bind(P(&a),army.p,d,true);
        if (d.ArmyFrame()) {
            a.Read(armyType,army.words);
            p=Word(army.p+0x270);
        } else if (d.Direct()) Call(0x67f9a0,{},{P(&a),p,U(d.Version()),0});
        else a.Read(dbType,reinterpret_cast<void*>(p));
        Require(p && Word(p)==0x136722c);
        if (d.ExtraFields()) Extra(P(&a),p,true);
        else {
            U ptr=1;
            Call(0x68b550,{0,0,0,0,P(&a),P(&ptr)});
            Require(ptr==Word(p+0x3c));
        }
        Require(Word(p+0x30)==army.p && Word(p+0x38)==P(&sim));
        Require(Word(p+0x34)==(d.HasMap()?P(&map):0));
        Require(Word(p+0x3c)==Word(army.p+0x2b8) && !!Word(p+0x3c)==d.HasInfluence());
        Require(Byte(p+0xf8)==d.Fog());
        for (U k=0;k<3;++k) {
            U bit=Call(0x4045a0,{0,d.Bit(k),p+0x88+k*40})&1;
            Require(bool(bit)==(k==0 || d.Version()>0));
        }
        for (U k=0;k<8;++k) {
            U q=p+0x40+k*8,id=d.Grid(k);
            Require(!!Word(q)==!!id && !!Word(q+4)==!!id);
            if (id) Require(Word(Word(q))==P(&map) && Word(Word(q)+32)==d.Step(id));
            U other=k<4 ? q+32:q-32;
            Require(Word(q)==Word(other) && Word(q+4)==Word(other+4));
            if (d.ArmyFrame() && k<4) {
                U slot=army.p+0x48+k*8;
                Require(Word(q)==Word(slot) && Word(q+4)==Word(slot+4));
            }
        }
        U head=Word(p+8),it=Word(head);
        for (U j:d.Order()) {
            Require(it!=head && Word(it+12)==refs.Source(d.Owner(j)));
            Require(Word(it+20)==d.Id(j) && Word(it+24)==refs.Contact(d.Contact(j)));
            Call(0x684e70,{0,0,P(&it)});
        }
        Require(it==head);
        for (U k=0;k<2;++k) {
            U list=p+16+16*k,base=Word(list+4);
            Require((Word(list+8)-base)/4==d.Size()+k);
            for (U j=0;j<d.Size()+k;++j) Require(Word(base+j*4)==refs.Contact(d.Contact(j+k)));
        }
    }
};
} // namespace recondb

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<recondb::Original>(argc>1 ? std::atoi(argv[1]):512,"recondb32.tmp");
}
