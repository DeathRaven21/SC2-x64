#include "sti_variable.h"

namespace stivar {
using sti32::Variable;
using sti32::Ref;
using sti32::Word;
namespace strings=sti32::strings;

static void PairHelpers() {
    for (U j=0;j<4;++j) {
        U p=Call(j%2 ? 0x6213d0:0x621420,{0,4});
        Check(p!=0);
        auto* pairs=reinterpret_cast<sti32::EntityPair*>(p);
        for (U k=0;k<4;++k) pairs[k].value.Init();
        Call(0x621310+16*j,{p,0,0,0,p});
        U fn[]{0x621350,0x621380,0x6213a0};
        Call(fn[j%3],{P(pairs+1),0,0,0,0,P(pairs+4)});
        Call(0x6213c0,{p});
    }
    Check(Call(0x6214b0)==~0u/0x128 && Call(0x6214c0)==~0u/0x128);
}
static void CopyHelpers() {
    for (U f:{0x60cc70,0x60cc80,0x60cc90,0x60cca0,0x610f10,0x613320,0x61f760,0x61f770,0x61fb20,0x61fb30,0x621370}) Call(f);
    Variable v{},dst{};
    v.Init();
    dst.Init();
    auto& a=v.arrays;
    U ids[]{10,11};
    sti32::UV uv[2]{{{},10},{{},11}};
    Check(Call(0x61f7a0,{P(ids)})==10);
    for (unsigned step=0;step<2;++step) {
        if (step) {
            Call(0x612010,{10,0,P(a.attach)});
            Call(0x611dd0,{P(a.uv)},{10});
        }
        Call(0x61f640,{a.attach[0]},{P(a.attach),P(ids),P(ids+2)});
        Call(0x61f9c0,{P(a.uv)},{a.uv[0],P(uv),P(uv+2)});
        Check(Word(a.attach[0]+4)==11 && Word(a.uv[0]+24)==10);
    }
    auto& b=dst.arrays;
    Call(0x61f8a0,{P(a.attach),0,0,0,P(b.attach)});
    Call(0x61fc60,{P(a.uv),P(b.uv)});
    Check(Word(b.attach[0]+8)==10 && Word(b.uv[0]+3*28+24)==11);
    Check(Call(0x61f7b0,{P(a.attach)})==a.attach[1] && Call(0x61f7d0,{P(a.attach)})==a.attach[1]);
    Check(Call(0x61f7c0,{P(a.attach)})==a.attach[0]);
    for (U j=0;j<4;++j) {
        Check(Call(0x61fb70+j*16,{P(a.uv)})==a.uv[j%2]);
        U temp[2]{};
        sti32::UV out[2]{};
        if (j%2) Call(0x61f580+48*j,{0,P(ids+2),P(ids)},{P(temp+2)});
        else Call(0x61f580+48*j,{P(temp+2),P(ids+2)},{P(ids)});
        Call(0x61f900+48*j,{P(out+2),0,P(uv+2)},{P(uv)});
        Check(!std::memcmp(temp,ids,sizeof temp) && !std::memcmp(out,uv,sizeof out));
        std::memset(temp,0,sizeof temp);
        std::memset(out,0,sizeof out);
        if (j%2) Call(0x61f780,{0,P(ids),P(ids+2)},{P(temp)});
        else Call(0x61f740,{P(temp),0,P(ids+2)},{P(ids)});
        Call(j%2 ? 0x61faf0:0x61fb40,{P(out),0,P(uv)},{P(uv+2)});
        Check(!std::memcmp(temp,ids,sizeof temp) && !std::memcmp(out,uv,sizeof out));
    }
    std::memset(v.words,255,sizeof v.words);
    Call(0x612500,{P(v.words)});
    for (auto x:v.words) Check(!x);
    v.Drop();
    dst.Drop();
}
static void Iterators(sti32::Collections& v,U i) {
    U first{},last{},p{},n=stivectors::Count(i);
    Check(Call(0x60c060,{0,P(v.ornaments)})>=n);
    Call(0x60c080,{P(&first),P(v.ornaments)});
    Call(0x60c090,{P(&last),P(v.ornaments)});
    Check(first==v.ornaments[1] && last==v.ornaments[2]);
    for (U j=0;j<2;++j) {
        auto* vec=j ? v.animations:v.ornaments;
        Call(0x60ccb0+16*j,{P(&first)},{vec[1]});
        Call(0x60cc40+16*j,{P(&last),n},{P(&first)});
        Check(last==vec[2] && Call(0x60ccd0+32*j,{P(&last),0,P(&first)})==n);
        Call(0x60cf60+32*j,{P(&p),first});
        Call(0x60cf70+32*j,{P(&p),n});
        Check(p==last);
        Call(0x60cfa0+16*j,{P(&p),0u-n});
        Check(p==first);
    }
}
struct Original : sti32::VariableSetup {
    Original() {
        PairHelpers();
        CopyHelpers();
        Variable v{},copy{},assigned{};
        v.Init();
        assigned.Init();
        Resize(v.arrays,1,0);
        auto inject=[](Variable& d,U bits,bool check) {
            auto& a=d.arrays;
            for (auto p:{P(d.vec),P(&d.f1c[1]),P(d.pose),P(&d.pose[1][5]),P(&d.f60),P(&d.f64),
                         a.ornaments[1]+40,a.animations[1]+16}) {
                if (check) Check(Word(p)==bits);
                else Word(p)=bits;
            }
            if (check) Check(Word(a.uv[0])==0x7f812345);
            else Word(a.uv[0])=bits;
        };
        inject(v,0x7f812345,false);
        Call(0x61fce0,{},{P(&copy),P(&v)});
        Call(0x760930,{},{P(&assigned),P(&copy)});
        inject(copy,0x7fc12345,true);
        inject(assigned,0x7fc12345,true);
        assigned.Drop();
        copy.Drop();
        v.Drop();
    }
    void Save(FILE* f,U n) {
        Sca();
        auto animation=Animation();
        Scm();
        auto model=Model();
        strings::RawMap strings{};
        strings::Init(strings,1);
        strings::Fill(strings,13);
        bvser32::Writer a(f);
        Bind(a);
        U owner[2]{},out=P(&a);
        Check(Call(0x611220,{P(&animation),P(owner)},{out})==out);
        Variable assigned{};
        assigned.Init();
        for (U i=0;i<n;++i) {
            Variable v{},copy{};
            v.Init();
            stivectors::Prepare(*this,v.arrays,animation,i);
            Fill(v,Sample(i),model,strings);
            Iterators(v.arrays,i);
            Check(Call(0x61fce0,{},{P(&copy),P(&v)})==P(&copy));
            Check(Call(0x760930,{},{P(&assigned),P(&copy)})==P(&assigned));
            Call(0x60dfb0,{P(copy.arrays.animations),0,P(assigned.arrays.animations)});
            ExpectVariable(copy,i);
            ExpectVariable(assigned,i);
            Check(assigned.model.ptr==v.model.ptr && assigned.model.control==v.model.control && assigned.strings.ptr==v.strings.ptr);
            Check(assigned.arrays.attach[0]!=v.arrays.attach[0] && assigned.arrays.uv[0]!=v.arrays.uv[0]);
            U p=P(&assigned);
            switch (i%5) {
            case 0: a.Write(type,&assigned); break;
            case 1: Call(0x609b70,{},{out,p,2,0}); break;
            case 2: Call(0x60d7e0,{p},{out}); break;
            case 3: Call(0x60e9e0,{p},{out}); break;
            case 4: Call(0x610030,{out},{p}); break;
            }
            if (i%2) Call(0x610d00,{},{out,P(&assigned.visibility),0});
            else Check(Call(0x6108e0,{0,0,0,0,0,out},{P(&assigned.visibility),0})==out);
            copy.Drop();
            v.Drop();
        }
        assigned.Drop();
        strings::Drop(strings,1);
        Call(0x5d9c40,{P(&model)});
        Call(0x5daf60,{P(&animation)});
    }
    void Load(FILE* f,U n) {
        bvser32::Reader a(f);
        Bind(a);
        U owner[2]{},in=P(&a);
        Sca();
        Ref animation{};
        Check(Call(0x6110a0,{},{in,P(&animation),P(owner)})==in && animation.ptr);
        seen=animation;
        Scm();
        Ref model{};
        strings::Shared strings{};
        Variable v{};
        v.Init();
        v.icon={&icon,nullptr};
        for (U i=0;i<n;++i) {
            U p=P(&v);
            switch (i%5) {
            case 0: a.Read(type,&v); break;
            case 1: Call(0x609b60,{},{in,p,2,0}); break;
            case 2: Call(0x60d7d0,{p},{in}); break;
            case 3: Call(0x60e9d0,{p},{in}); break;
            case 4: Call(0x60fcd0,{in},{p}); break;
            }
            int mode{};
            if (i%2) Call(0x610cd0,{0,0,0,0,in},{P(&mode),0});
            else Check(Call(0x610750,{in},{P(&mode),0})==in);
            Check(mode==v.visibility);
            if (!i) {
                Call(0x61fcc0,{P(&model),P(&v.model)});
                Call(0x61fcc0,{P(&strings),P(&v.strings)});
            }
            Check(!v.model.ptr || (model.ptr==v.model.ptr && model.control==v.model.control));
            Check(!v.strings.ptr || (strings.ptr==v.strings.ptr && strings.control==v.strings.control));
            ExpectVariable(v,i);
        }
        v.Drop();
        strings::Release(strings);
        Call(0x5d9c40,{P(&model)});
        Call(0x5daf60,{P(&animation)});
    }
};
} // namespace stivar

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anires::Run<stivar::Original>(argc>1 ? std::atoi(argv[1]) : 256,"stivariable32.tmp");
}
