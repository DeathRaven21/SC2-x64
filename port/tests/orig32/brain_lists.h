#pragma once
#include "platoon_archive.h"
#include "../brainlists_fixture.h"

namespace brainlists32 {
using namespace bvser32;
using brainlists::Require;
using brainlists::Sample;
inline U points,sites,point,indexed;

inline void Register() {
    platoon32archive::Register();
    for (U f:{0x1066ec0,0x1066ee0,0x1067f90,0x1067fb0,0x106ca30,0x106ca50,
              0x106cb70,0x106cb90,0xb661b0}) Call(f);
    points=Lookup(0x153fbf8);
    sites=Lookup(0x153fc50);
    point=Lookup(0x15346a0);
    indexed=Call(Slot(points,6),{0,points});
    Require(points && sites && point && indexed);
}
inline void Finish() {
    for (U f:{0x10a5180,0x10a5120,0x10a4eb0,0x10a4e50,0x109d520,0x109d4c0,
              0x109c400,0x109c3a0}) Call(f);
    platoon32archive::Finish();
}

struct References {
    squad32::References refs;
    rootplan32::Context context;
    template<class Archive> void Bind(Archive& a,bool reading) {
        refs.Bind(P(&a),reading);
        for (auto& c:context.commands) cmdlist32::Bind(a,reading,c.Addr(),cmdlist32::command);
    }
    U Unit(U k) { return k<4 ? refs.units[k].Obj():0; }
    struct Pair {
        int x,y;
        U unit[2]{},command[2]{};
        Pair(References& r,const Sample& d,U k) : x(d.X(k)),y(d.Y(k)) {
            Call(0x6307b0,{P(unit),r.Unit(d.Unit(k))});
            Call(0x630a40,{P(command),r.context.Command(d.Command(k))});
        }
        ~Pair() {
            Call(0x630a90,{0,P(command)});
            Call(0x630800,{0,P(unit)});
        }
    };
    void Fill(U list,U map,const Sample& d) {
        Call(Slot(indexed,2),{0,indexed},{list,d.Points()+3});
        Call(Slot(indexed,2),{0,indexed},{list,d.Points()});
        for (U k=0;k<d.Points();++k) {
            U ref[2]{};
            Call(Slot(indexed,0),{0,indexed},{P(ref),list,k});
            Require(ref[0]==Word(list+4)+24*k && ref[1]==point);
            for (U j=0;j<6;++j) Word(ref[0]+4*j)=platoon32archive::Raw(d.Axis(k,j));
        }
        for (U k=d.Sites();k>0;--k) {
            Pair pair(*this,d,k-1);
            U result[2]{};
            Call(0x6355d0,{},{map,P(result),P(&pair)});
            Require(result[1]&255);
        }
    }
    void CheckPair(U p,const Sample& d,U k) {
        Require(Word(p)==U(d.X(k)) && Word(p+4)==U(d.Y(k)));
        U unit=Word(p+8),cmd=Word(p+16);
        Require((unit?unit-4:0)==Unit(d.Unit(k)));
        Require((cmd?cmd-4:0)==context.Command(d.Command(k)));
    }
    void Verify(U list,U map,const Sample& d) {
        Require(Call(Slot(indexed,1),{0,indexed},{list})==d.Points());
        for (U k=0;k<d.Points();++k) {
            U ref[2]{};
            Call(Slot(indexed,0),{0,indexed},{P(ref),list,k});
            for (U j=0;j<6;++j) Require(Word(ref[0]+4*j)==platoon32archive::Raw(d.Axis(k,j)));
        }
        Require(Word(map+8)==d.Sites());
        U p=Word(Word(map+4));
        for (U k=0;k<d.Sites();++k) {
            Require(p!=Word(map+4));
            CheckPair(p+12,d,k);
            Call(0x636980,{0,0,P(&p)});
        }
        Require(p==Word(map+4));
    }
    ~References() { for (auto& u:refs.units) Require(!Word(u.Obj()+4)); }
};
} // namespace brainlists32