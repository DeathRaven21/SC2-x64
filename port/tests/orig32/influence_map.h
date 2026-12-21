#pragma once
#include "orig32.h"
#include "../influence_fixture.h"

namespace influence32 {
using namespace influence;
inline U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct Map {
    U raw[12]{};
    U Value() { return P(raw); }
    void Init(U sim,U army) {
        Require(Call(0x82d520,{},{Value(),sim,army})==Value());
        Require(raw[0]==army && raw[4]==32 && raw[1]==raw[2]*raw[3]);
        Require(raw[10]-raw[9]==60*raw[1]);
        Word(army+0x2b8)=Value();
        Require(Call(0x80b6b0,{0,army})==Value());
    }
    void Reset() {
        Word(raw[0]+0x2b8)=0;
        Call(0x82d820,{},{Value()});
    }
    U Cell(int i) { return raw[9]+60*i; }
    int Index(const Point& p) { return int(Call(0x82cf30,{0,0,0,0,Value()},{P(&p)})); }
    Point Center(int i) {
        Point v{};
        Require(Call(0x82cf90,{0,0,0,0,0,P(&v)},{Value(),U(i)})==P(&v));
        return v;
    }
    Scores ScoresAt(int i,int army) {
        U cell=Cell(i);
        Require(Word(cell+16)+20*army<Word(cell+20));
        Require(Word(cell+32)+20*army<Word(cell+36));
        Require(Word(cell+48)+40*army<Word(cell+52));
        return {reinterpret_cast<S*>(Word(cell+16))+10*army,reinterpret_cast<S*>(Word(cell+32))+10*army,
                reinterpret_cast<float*>(Word(cell+48))+10*army};
    }
    void Assign(int a,const Point& p,int type,S amount,float rate) {
        Call(0x82deb0,{P(&p),Value(),0,0,0,U(a),Bits(rate)},{U(type),U(amount)});
    }
    S Get(int i,int type,int a) { return S(Call(0x82c740,{U(a),Cell(i)},{U(type)})); }
    void Recalculate(int i) { Call(0x82ce10,{0,0,0,0,Cell(i)}); }
    void Decay(int i) { Call(0x82cb80,{Cell(i)}); }
    S Query(const Point& p,int i,int r,bool restrictArea,int t,int a) {
        auto args={U(r),U(restrictArea),U(t),U(a)};
        S v=S(Call(0x82e110,{P(&p),Value()},args));
        Require(v==S(Call(0x82d4f0,{U(i),Value()},args)));
        Require(v==S(Call(0x82d3e0,{},{Value(),U(i)%raw[2],U(i)/raw[2],U(r),U(restrictArea),U(t),U(a)})));
        return v;
    }
};
} // namespace influence32
