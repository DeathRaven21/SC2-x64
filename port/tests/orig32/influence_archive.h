#pragma once
#include "unit_types.h"
#include "blueprint_types.h"
#include "influence_map.h"
#include "../influencearchive_fixture.h"

namespace influencearchive {
using bvser32::Lookup;
using bvser32::Word;
using bvser32::Slot;
using bvser32::Reader;
using bvser32::Writer;
using influence32::Map;
inline U types[10]{},armyType,unitType;

inline void Register() {
    unit32::Register();
    for (U f:{0x82f820,0x82f960,0x82fd30,0x82ff20,0x830130,0x830fe0}) {
        U node=Call(f)+4;
        Require(node && Word(node) && Word(node+4));
    }
    for (U f:{0x82f850,0x82f880,0x82f990,0x82f9c0,0x82fb70,0x82fba0,0x82fd60,0x82fd90,
              0x82ff50,0x82ff80,0x830160,0x830190}) {
        U node=Call(f);
        Require(node && Word(node)==node && Word(node+4)==node);
    }
    for (U f:{0x1069950,0x1069ef0,0x1066fe0,0x1067000,0x106b120,0x107d9f0,0x106b3a0,0x106b3c0,
              0x107e3e0,0x107e400,0x107e440,0x107e480,0x107e4a0,0x107e4e0,0x107e500,0x107e540,
              0x107e560,0x107e5a0,0x107e5c0,0x107e600,0x107e620,0x107e640,0x107e660,0x107e680,
              0xb661b0}) Call(f);
    unitType=Lookup(0x1539c60);
    armyType=Lookup(0x153fe98);
    Require(Word(unitType+8)==0x900 && Word(armyType+8)==0x268);
    constexpr U descriptors[]{0x1544f00,0x155a570,0x155a598,0x155a5b4,0x155a5d0,
                              0x155a5f8,0x155a648,0x155a6a8,0x155a728,0x155a778};
    constexpr U sizes[]{48,40,20,40,60,12,16,12,16,16};
    for (U i=0;i<10;++i) types[i]=bptest::Describe(descriptors[i],sizes[i]);
    for (U f:{0x82f850,0x82f990,0x82fb70,0x82fd60,0x82ff50,0x830160,
              0x830f20,0x830f80,0x830fe0,0x8318b0,0x831910,0x831970,0xb661b0}) Call(f);
    Require(Word(types[0]+24)==0x82f8b0 && Word(types[0]+0x50)==0x835ce0);
    Require(Word(types[1]+28)==0x82fb20 && Word(types[1]+20)==0x82fb30);
    for (U f:{0x82f7d0,0x82fad0,0x82fcb0,0x82fea0,0x8300a0}) {
        U scratch[27]{};
        Call(0xb5cb00,{0,P(scratch)});
        if (f==0x8300a0) {
            Call(0x8300e0,{P(scratch)});
            Require(scratch[3]==1);
        }
        Call(f,{0,0,0,0,P(scratch)});
        Require(scratch[0]==0x131f4a4);
    }
}
inline void Finish() {
    for (U t:types) bptest::ReleaseType(t);
    for (U f:{0x10b0ae0,0x10b0b10,0x10b0b40,0x10b0b70,0x10b0ba0,0x10b0bd0,0x10b0c30,0x10b0c90,0x10b0cf0,0x10b0d50,
              0x10b0ab0,0x10b0a50,0x10b0a20,0x10b09c0,0x10b0990,0x10b0930,
              0x10b0900,0x10b08a0,0x10b0870,0x10b0840,0x10b07e0}) Call(f);
}

inline void Resize(U type,U p,U n) {
    U index=Call(Slot(type,6),{0,type});
    Require(index==type+0x64);
    Call(Slot(index,2),{0,index},{p,n});
    Require(Call(Slot(index,1),{0,index},{p})==n);
    if (n) {
        U ref[2]{};
        Call(Slot(index,0),{0,index},{P(ref),p,n-1});
        Require(ref[0]==Word(p+4)+(n-1)*Word(ref[1]+8));
        U copy[2]{};
        U fn=type==types[6] ? 0x836530:type==types[8] ? 0x836570:0x8365a0;
        Require(Call(fn,{ref[0],0,0,0,P(copy)})==P(copy) && copy[0]==ref[0] && copy[1]==ref[1]);
    }
}

struct Original {
    alignas(8) U army[0x268/4]{0x137c734};
    U unit[0x900/4]{0x135aef0};
    static void Register() { influencearchive::Register(); }
    static void Finish() { influencearchive::Finish(); }
    template<class Archive> void Bind(Archive& a,bool reading) {
        U refs[][2]{{P(army),armyType},{P(unit),unitType}};
        for (auto& ref:refs) {
            if (reading) Call(0xb668c0,{0,0,0,0,0,P(&a)},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,P(&a)});
        }
    }

    void Init(Map& m,const Scenario& s,bool preset=false) {
        Require(Call(0x82ce90,{},{m.Value()})==m.Value());
        m.raw[0]=s.HasOwner() ? P(army):0;
        m.raw[1]=s.Count(); m.raw[2]=s.Width(); m.raw[3]=s.Height(); m.raw[4]=s.CellSize();
        Resize(types[6],m.Value()+32,s.Count());
        for (U i=0;i<s.Count();++i) {
            U cell=m.Cell(i);
            Resize(types[8],cell+12,s.Armies());
            Resize(types[8],cell+28,s.Armies());
            Resize(types[9],cell+44,s.Armies());
            if (preset) for (U k=0;k<s.Armies();++k) s.Preset(m.ScoresAt(i,k));
        }
    }
    void Fields(Map& m,const Scenario& s,bool reading) {
        Require(m.raw[0]==(s.HasOwner() ? P(army):0) && m.raw[1]==s.Count() &&
                m.raw[2]==s.Width() && m.raw[3]==s.Height() && m.raw[4]==s.CellSize());
        Require(m.raw[10]==m.raw[9]+s.Count()*60);
        U total=0;
        for (U i=0;i<s.Count();++i) {
            U cell=m.Cell(i);
            if (reading) Require(Word(cell+8)==s.Contacts(i));
            for (U k=0;k<s.Contacts(i);++k) {
                U id=s.Id(i,k);
                if (!s.GridOnly()) {
                    U& value=Word(Call(0x830880,{m.Value()+20,P(&id)}));
                    if (reading) Require(value==i);
                    else value=i;
                    ++total;
                }
                auto c=s.Get(id);
                U p=Call(0x8301f0,{cell,0,0,0,0,P(&id)});
                U expected[]{id,c.owner ? P(army):0,Bits(c.position.x),Bits(c.position.y),Bits(c.position.z),
                             c.blueprint ? P(unit):0,c.layer,c.identified,Bits(c.scale),c.ticks};
                for (U j=0;j<10;++j) {
                    auto& word=Word(p+4*j);
                    if (reading) Require((j==7 ? (word&255):word)==expected[j]);
                    else word=expected[j];
                }
            }
            for (U k=0;k<s.Armies();++k) s.Fill(m.ScoresAt(i,k),i,k,reading);
            if (reading) {
                bptest::Lexical(types[7],cell);
                bptest::Lexical(types[8],cell+12);
                bptest::Lexical(types[9],cell+44);
            }
        }
        Require(m.raw[7]==total);
        if (reading) {
            bptest::Lexical(types[5],m.Value()+20);
            bptest::Lexical(types[6],m.Value()+32);
        }
    }
    static void Extras(U a,Map& m,const Scenario& s,bool reading) {
        if (!s.GridOnly() || s.Legacy()) return;
        auto field=[&](U index,U p) {
            constexpr U read[]{0x8366a0,0x836730,0x8367b0,0x836840};
            constexpr U write[]{0x8366f0,0x836770,0x836800,0x836890};
            if (s.i&16) {
                if (reading) Call(0x837350+index*0x70,{0,0,0,0,a},{p,0});
                else Call(0x837380+index*0x70,{},{a,p,0});
            } else if (reading) Require(Call(read[index],{a},{p,0})==a);
            else Require(Call(write[index],{0,0,0,0,0,a},{p,0})==a);
        };
        U cell=m.Cell(0);
        field(0,cell);
        if (s.Contacts(0)) {
            U key=s.Id(0,0);
            field(1,Call(0x8301f0,{cell,0,0,0,0,P(&key)}));
        }
        if (s.Armies()) {
            field(2,Word(cell+16));
            field(3,Word(cell+48));
        }
    }
    void Write(FILE* f,const Scenario& s) {
        Map m;
        Init(m,s);
        Fields(m,s,false);
        Writer a(f);
        Bind(a,false);
        if (s.GridOnly()) Call(Word(types[4]+20),{},{P(&a),m.Cell(0),U(!s.Legacy()),0});
        else if (s.Mode()==2 && (s.i&8)) Call(0x835d50,{m.Value()},{P(&a)});
        else if (s.Mode()==2) Call(Word(types[0]+20),{},{P(&a),m.Value(),0,0});
        else if (s.Mode()) a.Write(types[0],m.raw);
        else {
            U ref[2]{},owner[2]{};
            Require(Call(0x835d10,{m.Value(),0,0,0,P(ref)})==P(ref));
            Require(ref[0]==m.Value() && ref[1]==types[0]);
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
        }
        Extras(P(&a),m,s,false);
        Call(0x82d820,{},{m.Value()});
    }
    void Read(FILE* f,const Scenario& s) {
        Reader a(f);
        Bind(a,true);
        Map local;
        Map* m=&local;
        if (s.GridOnly()) {
            Init(local,s,true);
            Call(Word(types[4]+28),{},{P(&a),local.Cell(0),U(!s.Legacy()),0});
        } else if (s.Mode()==2) {
            U info[6]{0,0,0,0,0,1};
            if (s.i&8) Call(0x835d00,{0,0,0,0,P(info)});
            else Call(Word(types[0]+24),{},{P(&a),0,0,P(info)});
            Require(info[1]==types[0] && info[4]==1 && info[5]==1);
            m=reinterpret_cast<Map*>(info[0]);
            if (s.i&8) Call(0x835d40,{P(&a),m->Value()});
            else Call(Word(types[0]+28),{},{P(&a),m->Value(),0,0});
        } else if (s.Mode()) {
            Call(0x82ce90,{},{local.Value()});
            a.Read(types[0],local.raw);
        } else {
            U owner[2]{};
            U result=Call(0xb66610,{},{P(&a),P(owner)});
            Require(result && Word(result+4)==types[0] && Word(result+16)==1);
            Word(result+16)=2;
            m=reinterpret_cast<Map*>(Word(result));
        }
        Extras(P(&a),*m,s,true);
        Fields(*m,s,true);
        if (m==&local) Call(0x82d820,{},{m->Value()});
        else Call(0x835ce0,{},{m->Value()});
    }
};
} // namespace influencearchive
