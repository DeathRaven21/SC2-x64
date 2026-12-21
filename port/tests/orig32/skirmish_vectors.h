#pragma once
#include "skirmish_types.h"
#include "blueprint_vector.h"
#include "../float_fixture.h"

namespace abilityvec {
struct VectorSlots {
    U desc,item,name,init,destroy,lookup,ref,read,write,load,save;
};
inline constexpr VectorSlots slots[]={
    {0x1538b50,0x15388f8,0x57f550,0x57f5f0,0x589b30,0x57f250,
     0x587ac0,0x587c40,0x587c90,0x5897b0,0x5897e0},
    {0x1538c28,0x1538b50,0x57f740,0x57f7e0,0x589b90,0x582590,
     0x587af0,0x587cd0,0x587d20,0x589820,0x589850},
    {0x1538bb8,0x153897c,0x57fb30,0x57fbd0,0x589bf0,0x5825b0,
     0x587b20,0x587d60,0x587db0,0x589890,0x5898c0},
    {0x1538d10,0x1538bb8,0x57fd30,0x57fdd0,0x589c50,0x582640,
     0x587b50,0x587df0,0x587e80,0x589900,0x589930},
    {0x1538e00,0x1538a04,0x580110,0x5801b0,0x589cb0,0x582660,
     0x587b80,0x587ec0,0x587f10,0x589970,0x5899a0},
    {0x1538e78,0x1538a90,0x580480,0x580520,0x589d10,0x582680,
     0x587bb0,0x587f50,0x587fe0,0x5899e0,0x589a10},
    {0x1538ee8,0x1538abc,0x580680,0x580720,0x589d70,0x5826a0,
     0x587be0,0x588020,0x588070,0x589a50,0x589a80},
    {0x1538f58,0x1538ae8,0x580850,0x5808f0,0x589dd0,0x5826c0,
     0x587c10,0x5880b0,0x588100,0x589ac0,0x589af0},
};
inline U types[8],items[8],indices[8],strIndex;
inline void RegisterVectors() {
    skirmish32::RegisterTypes();
    for (U f=0x1069850;f<0x1069950;f+=32) Call(f);
    for (U i=0;i<8;++i) {
        U t=types[i]=Lookup(slots[i].desc);
        Check(t==0x19382e8-104*i && Word(t+8)==16 && Word(t+12)==1);
        U index=indices[i]=Call(Slot(t,6),{0,t});
        Check(index==t+100 && !Call(Slot(t,6)));
        Check(Slot(t,3)==slots[i].name && Slot(t,9)==slots[i].init && Slot(t,2)==slots[i].destroy);
        items[i]=Lookup(slots[i].item);
        Check(items[i] && items[i]==Call(slots[i].lookup));
    }
    U strings=Lookup(0x1535450);
    strIndex=Call(Slot(strings,6),{0,strings});
}
inline void EndVectors() {
    for (U i=0;i<8;++i) {
        Call(0x10a0560-i*48);
        Call(0x10a0830-i*96);
        Check(Word(types[i])==0x131f4a4);
    }
}
inline void Resize(U idx,U obj,U count) {
    Call(Slot(idx,2),{0,idx},{obj,count});
    Check(Call(Slot(idx,1),{0,idx},{obj})==count);
}
inline void DropVector(U k,Vector& v) {
    Resize(indices[k],P(&v),0);
    if (v.begin) Call(0xbbc8a0,{},{v.begin});
    v={};
}
inline void SetText(U p,U code,U index,bool fill) {
    const auto& text=*reinterpret_cast<stats32::Text*>(p);
    auto label=Label(code,index);
    if (fill) Call(0x405770,{0,p},{P(label.data()),U(label.size())});
    Check(std::string(text.c_str(),text.size)==label);
}
inline void Strings(U p,U code,bool fill) {
    if (fill) Resize(strIndex,p,code%4);
    Check(Call(Slot(strIndex,1),{0,strIndex},{p})==code%4);
    for (U j=0;j<code%4;++j) SetText(Word(p+4)+j*28,code,j,fill);
}
inline void Sample(U k,U p,U code,bool fill) {
    if (k==1 || k==3) {
        if (fill) Resize(indices[k-1],p,code%4);
        Check(Call(Slot(indices[k-1],1),{0,indices[k-1]},{p})==code%4);
        for (U j=0;j<code%4;++j)
            Sample(k-1,Word(p+4)+j*Word(items[k-1]+8),code+j,fill);
        return;
    }
    auto store=[&](U offset,U value) {
        if (fill) Word(p+offset)=value;
        Check(Word(p+offset)==value);
    };
    switch (k) {
    case 0: {
        auto& c=*reinterpret_cast<skirmish32::Condition*>(p);
        store(8,code%68);
        SetText(p+12,code,0,fill);
        SetText(p+40,code,1,fill);
        SetText(p+84,code,2,fill);
        SetText(p+152,code,3,fill);
        store(68,code);
        if (fill) {
            c.set1.Reset();
            c.set1.Add(code%64);
            c.set1.Add(code%64+150);
        }
        Check(Call(0x4012e0,{},{P(&c.set1.first)})==2);
        break;
    }
    case 2: SetText(p,code,0,fill); store(28,code); break;
    case 4:
        store(0,code%11);
        SetText(p+8,code,0,fill);
        Strings(p+36,code,fill);
        SetText(p+68,code,1,fill);
        store(96,code);
        break;
    case 5: Strings(p,code,fill); store(20,code); break;
    case 6: store(0,code%10); store(4,floats::Bits(float(code))); break;
    case 7: store(0,code%38); store(4,floats::Bits(float(code))); break;
    }
}
} // namespace abilityvec
