#pragma once
#include "sti_entity_support.h"
#include "blueprint_types.h"
#include "../sticollections_fixture.h"

namespace sti32 {
using namespace stivectors;

struct Ornament {
    U mesh;
    float pose[7];
    U index0,index1;
    float f0,f1;
    bool b0,b1;
};
struct UV { float values[6]; U index; };
struct AnimationInfo { Ref animation; U id,tick; float rate; bool looping; };
static_assert(sizeof(Ornament)==52 && sizeof(UV)==28 && sizeof(AnimationInfo)==24);

struct Collections {
    U attach[5],padding0,ornaments[4],uv[11],padding1,animations[4];
    U Address(U kind) {
        U offsets[]{0,0x18,0x28,0x58};
        return P(this)+offsets[kind];
    }
    void Init() {
        constexpr U ctors[]{0x609c10,0x609c30,0x609c40,0x609c60};
        for (U j=0;j<4;++j) Check(Call(ctors[j],{Address(j)})==Address(j));
    }
    void Reset(U n) {
        Call(0x612910+48*(n%3),{0,0,0,0,P(attach)});
        Call(0x612780+48*(n%3),{0,0,0,0,P(uv)});
        Check(attach[0]==P(attach+4) && attach[1]==attach[0] && attach[2]==attach[0]+4);
        Check(uv[0]==P(uv+4) && uv[1]==uv[0] && uv[2]==uv[0]+sizeof(UV));
    }
    void Drop(U i) {
        Reset(i);
        Call(i&1 ? 0x6128a0:0x6128d0,{0,0,0,0,P(ornaments)});
        Call(i&1 ? 0x6126f0:0x612730,{0,0,0,0,P(animations)});
        Check(!ornaments[1] && !animations[1]);
    }
};
static_assert(sizeof(Collections)==0x68);

struct CollectionSetup : EntitySetup {
    U vectors[4]{},indices[4]{};
    Ref seen{};
    CollectionSetup() {
        constexpr U desc[]{0x153dc48,0x153dc88,0x153dcf4,0x153dd38};
        constexpr U read[]{0x60ac50,0x60add0,0x60b010,0x60b1c0};
        constexpr U write[]{0x60ad10,0x60af50,0x60b100,0x60b3a0};
        for (U j=0;j<4;++j) {
            Call(0x106b700+32*j);
            auto t=vectors[j]=Lookup(desc[j]);
            Check(t==0x1938d10-104*j && Word(t+8)==16 && Word(t+12)==1);
            Check(Word(t+28)==read[j] && Word(t+20)==write[j]);
            Check(t==Call(0x610e50+32*j) && bptest::Name(t)==bptest::Name(t));
            if (!(j&1)) Check(t==Call(0x610ed0+j*16));
            auto index=indices[j]=Call(Slot(t,6),{0,t});
            Check(index==t+100 && !Call(Slot(t,6)));
            bptest::ReleaseType(t);
            std::printf("%s %u\n",bptest::Name(t),Word(t+12));
        }
    }
    ~CollectionSetup() {
        for (U j=4;j--;) {
            Call(0x10a3860-j*48);
            Call(0x10a3a10-j*96);
            Check(Word(vectors[j])==0x131f4a4);
        }
    }
    void Resize(Collections& v,U n,U i) {
        for (U j=0;j<4;++j) {
            U idx=indices[j],p=v.Address(j);
            if ((i&1) && j==1) Call(0x60aa50,{},{p,n});
            else if ((i&1) && j==3) Call(0x60ab80,{0,0,p},{n});
            else Call(Slot(idx,2),{0,idx},{p,n});
            Check(Call(Slot(idx,1),{0,idx},{p})==n);
        }
    }
    U Item(Collections& v,U j,U k) {
        U idx=indices[j],p=v.Address(j),ref[2]{},other[2]{};
        Check(Call(Slot(idx,0),{0,idx},{P(ref),p,k})==P(ref));
        Check(ref[1]==types[j+1]);
        Check(Call(0x60d7f0+48*j,{ref[0],0,0,0,P(other)})==P(other));
        Check(ref[0]==other[0] && ref[1]==other[1]);
        constexpr U at[]{0x60aa40,0x60aac0,0x60ab70,0x60abc0};
        Check(Call(at[j],!j ? Regs{p,0,k}:Regs{k,p,p})==ref[0]);
        if (!j) Check(Call(0x60b7d0,{p,0,k})==ref[0]);
        return ref[0];
    }
    void Assign(Collections& v,U k,const Values& x,const Ref& resource) {
        Word(Item(v,0,k))=x.attach;
        auto& o=*reinterpret_cast<Ornament*>(Item(v,1,k));
        o.mesh=x.mesh ? P(mesh):0;
        std::memcpy(o.pose,x.pose,sizeof x.pose);
        o.index0=x.index0;
        o.index1=x.index1;
        o.f0=x.f0;
        o.f1=x.f1;
        o.b0=x.b0;
        o.b1=x.b1;
        auto& u=*reinterpret_cast<UV*>(Item(v,2,k));
        std::memcpy(u.values,x.uv,sizeof x.uv);
        u.index=x.index;
        auto& a=*reinterpret_cast<AnimationInfo*>(Item(v,3,k));
        Ref empty{};
        Call(0x60f790,{x.animation ? P(&resource):P(&empty),0,0,0,P(&a.animation)});
        a.id=x.track0;
        a.tick=x.track1;
        a.rate=x.phase;
        a.looping=x.enabled;
    }
    void Expect(Collections& v,U k,const Values& x) {
        auto& o=*reinterpret_cast<Ornament*>(Item(v,1,k));
        auto& u=*reinterpret_cast<UV*>(Item(v,2,k));
        auto& a=*reinterpret_cast<AnimationInfo*>(Item(v,3,k));
        Check(!o.mesh || o.mesh==P(mesh));
        if (a.animation.ptr) {
            if (!seen.ptr) seen=a.animation;
            Check(seen.ptr==a.animation.ptr && seen.control==a.animation.control);
        }
        stivectors::Verify(x,Word(Item(v,0,k)),bool(o.mesh),o.pose,o.index0,o.index1,o.f0,o.f1,
                           o.b0,o.b1,u.values,u.index,bool(a.animation.ptr),a.id,a.tick,a.rate,a.looping);
    }
    void Verify(Collections& v,U i) {
        for (U j=0;j<4;++j) {
            U idx=indices[j],p=v.Address(j);
            Check(Call(Slot(idx,1),{0,idx},{p})==Count(i));
            bptest::Lexical(vectors[j],p);
        }
        std::printf("%u %u\n",(v.attach[2]-v.attach[0])/4,U((v.uv[2]-v.uv[0])/sizeof(UV)));
        for (U k=0;k<Count(i);++k) Expect(v,k,Sample(i,k));
    }
};
} // namespace sti32
