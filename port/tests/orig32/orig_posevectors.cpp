#include "scm_resource.h"
#include "../posevectors_fixture.h"

namespace posevectors {
using scm32::Word;
struct Vector32 {
    U proxy,begin,end,cap;
};
struct Original {
    Original() {
        scm32::Prepare();
        U p=Call(0xefe00e,{},{128});
        Call(0xb317c0,{},{p});
        Call(0x5fb000,{0,0,0,0,p});
        Call(0x5fb000);
    }
    void Skeleton() {
        scm32::Resource mesh;
        Check(mesh.Load("/mesh"));
        U root=mesh.skeleton;
        U first=Word(root+12),end=Word(root+16),n=(end-first)/136;
        U i=trial%n,source=first+136*i;
        Check(!Call(0x5fd940,{0,0,0,0,root,n}) && !Call(0x5fd940,{0,0,0,0,root,~0u}));
        Check(Call(0x5fd940,{0,0,0,0,root,i})==source);
        std::vector<U> a(34*n),b(34*n);
        U x=P(a.data()),y=P(b.data());
        Check(Call(0x5f69a0,{0,0,source,0,n,x})==x+136*n);
        Check(Word(x+136*(n-1))==Word(source));
        Check(Call(0x5f7520,{0,0,end},{first,y})==y+136*n);
        Call(0x5f7550,{x,0,0,0,0,x+136*n},{first});
        Check(Word(x+136*(n-1))==Word(first));
        Check(Call(0x5f7580,{},{y,y+136*n,x+136*n})==x);
        Check(!std::memcmp(a.data(),reinterpret_cast<void*>(first),136*n));
        U item=x+136*i;
        U rot[4]{};
        Check(Call(0x5f6de0,{0,P(rot)},{item+8})==P(rot));
        Words(rot,16);
        std::printf("%s ",reinterpret_cast<char*>(Word(item)));
        Emit(Word(item+4));
        Words(reinterpret_cast<void*>(item+36),28);
        std::vector<U> pairs(2*n),copy(2*n);
        for (U j=0;j<n;++j) {
            pairs[2*j]=Word(first+136*j);
            pairs[2*j+1]=Word(first+136*j+4);
        }
        U begin=P(pairs.data()),dest=P(copy.data());
        Check(Call(0x5f7640,{0,0,begin},{begin+8*n,dest})==dest+8*n);
        Check(copy==pairs);
        Call(0x5f7670,{0,begin+8*i,dest+8*n},{dest});
        Check(copy[2*n-1]==pairs[2*i+1] && copy[2*n-2]==pairs[2*i]);
        Check(Call(0x5f76a0,{0,begin+8*n,begin},{dest+8*n})==dest);
        Check(copy==pairs);
        Vector32 ids{};
        for (U j=0;j<Count();++j) {
            U index=(j+trial)%(j+1),out=0,value=Message(j);
            Check(Call(0x5f3c40,{0,0,P(&value),0,0,P(&ids)},{P(&out),ids.begin+4*index})==P(&out));
            Check(out==ids.begin+4*index);
        }
        for (U p=ids.begin;p<ids.end;p+=4) Emit(Word(p));
        Call(0xbbc8a0,{},{ids.begin});
        mesh.Drop();
    }
    static void Drop(Vector32& v,U kind,bool variant) {
        constexpr U dtor[]{0x5fe190,0x5fdd90,0x5fdb50,0x5fe440};
        U fn=dtor[kind]+(variant ? (kind==3 ? 48u : 64u) : 0u);
        Call(fn,{0,0,0,0,P(&v)});
        Check(!v.begin && !v.end && !v.cap);
    }
    static void Allocate(Vector32& v,U kind,U count) {
        constexpr U allocate[]{0x5fe380,0x5fdf90,0x5fd840,0x5fe610};
        Check(Call(allocate[kind],{count,0,0,0,count,P(&v)})&255);
        Check(v.begin==v.end && v.cap>v.begin);
    }
    void Vector(U kind) {
        constexpr U steps[]{8,28,24,100},offsets[]{0,24,20,92};
        const U stride=steps[kind];
        U control=Call(0xefe00e,{},{128}),owner=0;
        Call(0xb317c0,{},{control});
        Word(control+0x64)=Message(33);
        Call(0x5f8d10,{0,P(&owner)},{control});
        Check(Word(owner+4)==1);
        Vector32 source{},copy{},other{},range{};
        Allocate(source,kind,Count()+5);
        auto insert=[&](U i,U index) {
            U value[25]{};
            U p=P(value),out=0;
            if (kind==0) {
                value[0]=control;
                value[1]=owner;
            } else if (kind==1) {
                value[0]=floats::Bits(float(i));
                value[1]=floats::Bits(-float(i));
                value[2]=floats::Bits(.25f);
                value[3]=floats::Bits(.75f);
                value[4]=control;
                value[5]=owner;
            } else if (kind==2) {
                value[0]=floats::Bits(float(i));
                value[1]=floats::Bits(.625f);
                value[2]=floats::Bits(float(trial));
                value[3]=control;
                value[4]=owner;
            } else {
                Call(0x5fd470,{p});
                value[11]=floats::Bits(float(i));
                value[24]=i;
            }
            if (kind) Word(p+offsets[kind])=Message(i);
            if (!kind) Call(0x5f3390,{},{P(&source),source.begin+stride*index,1,p});
            else {
                constexpr U selectors[]{0,0x5f3720,0x5f1d60,0x5f6a70};
                Check(Call(selectors[kind],{0,0,0,0,0,P(&source)},{P(&out),source.begin+index*stride,p})==P(&out));
                Check(out==source.begin+index*stride);
            }
        };
        for (U j=0;j<Count();++j) insert(j,j);
        insert(25,0);
        insert(30,Count()/2);
        Check(source.end==source.begin+(Count()+2)*stride);
        constexpr U copyFn[]{0x5f8560,0x5f8740,0x5f89a0};
        if (kind==3) Check(Call(0x5f8360,{0,P(&source)},{P(&copy)})==P(&copy));
        else Check(Call(copyFn[kind],{},{P(&copy),P(&source)})==P(&copy));
        Check(copy.end-copy.begin==source.end-source.begin);
        if (kind!=3) {
            constexpr U swaps[]{0x5f7230,0x5f72f0,0x5f73c0};
            Call(swaps[kind],{P(&copy),0,P(&other)});
            Call(swaps[kind],{P(&copy),0,P(&copy)});
            Check(!copy.begin && other.begin);
            Call(0x5f7c00+80*kind,{P(&other),0,P(&copy)});
            Check(!other.begin && copy.begin);
        }
        Allocate(range,kind,Count()+2);
        if (!kind) range.end=Call(0x5fa380,{0,0,0,0,copy.end},{copy.begin,range.begin});
        if (kind==1) range.end=Call(0x5fa3e0,{0,0,copy.end},{copy.begin,range.begin});
        if (kind==2) range.end=Call(0x5fb910,{},{copy.begin,copy.end,range.begin});
        if (kind==3) range.end=Call(0x5fa320,{0,0,copy.end},{copy.begin,range.begin});
        Check(range.end==range.cap);
        if (!kind) Check(Call(0x5f6f10,{},{source.begin,source.end,range.begin})==range.end);
        if (kind==1) Check(Call(0x5f7160,{source.begin,range.begin},{source.end})==range.end);
        for (U i=0;i<Count()+2;++i) {
            auto code=[&](U p) { return kind ? Word(p+offsets[kind]) : Word(Word(p)+0x64); };
            U actual=code(range.begin+i*stride);
            Check(actual==code(source.begin+i*stride));
            Emit(actual);
        }
        Emit(Word(owner+4));
        if (kind!=3) {
            constexpr U destroy[]{0x5fe160,0x5fdd60,0x5fdb20};
            Call(destroy[kind],{0,range.end},{range.begin});
            range.end=range.begin;
        }
        Drop(range,kind,false);
        Drop(copy,kind,true);
        Drop(source,kind,trial&1);
        Check(Word(owner+4)==1);
        Call(0x429250,{0,owner});
    }
};
} // namespace posevectors
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return posevectors::Run<posevectors::Original>(argc,argv);
}
