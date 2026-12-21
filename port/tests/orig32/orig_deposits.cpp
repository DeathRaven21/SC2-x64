#include "blueprint_types.h"
#include "frustum.h"
#include "../deposits_fixture.h"

namespace deposits {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
static U resources,indexed,deposit;
struct Original {
    U ref[2]{},storage[5]{};
    static void Init() {
        bvser32::Redirect();
        for (U f:{0x10671c0,0x10671e0,0x1064720,0x10646c0,0x1064700,0x10646e0,0xb5d550,0xb5e800,0xb6fe20,0xb703a0,
                  0x106a8c0,0x106a8e0,0x106a920,0x106a940,0x106a980,0x106a9a0,
                  0x106aa80,0x106aaa0,0x106aad0,0xb661b0}) Call(f);
        auto t=bptest::Describe(0x153bf14,4);
        std::printf("%s",reinterpret_cast<char*>(Word(t+0x64)));
        for (U p=Word(t+0x6c);p!=Word(t+0x70);p+=8)
            std::printf(" %u=%s",Word(p),reinterpret_cast<char*>(Word(p+4)));
        std::puts("");
        deposit=bptest::Describe(0x153bf38,20);
        bptest::Describe(0x153bf80,4);
        bptest::Describe(0x153bfa0,4);
        resources=bptest::Describe(0x153bf5c,20);
        U v=bptest::Describe(0x153bfc8,16);
        indexed=Call(Slot(v,6),{0,v});
        Check(indexed && Lookup(0x15346e0));
        U obj[5]{};
        Check(Call(0x5e88c0,{},{P(obj)})==P(obj));
        Call(0x5e8900,{0,P(obj)});
        U absent[2]{};
        Call(Word(resources+0x54),{},{P(absent),0});
        Check(!absent[0] && absent[1]==resources);
        for (U d:{0x153bf38,0x153bf80,0x153bfa0,0x153bf5c,0x153bfc8}) bptest::ReleaseType(Lookup(d));
    }
    U Obj() { return ref[0]; }
    U Vector() { return Obj()+4; }
    U Invoke(int i,std::initializer_list<U> args) {
        return Call(Slot(Obj(),i),{0,Obj()},args);
    }
    Original() {
        if (trial&1) Call(Word(resources+0x48),{},{P(ref)});
        else Call(Word(resources+0x54),{},{P(ref),P(storage)});
        Check(Obj() && ref[1]==resources && Invoke(3,{})==Vector() && Invoke(4,{})==Vector());
    }
    ~Original() { Call(Word(resources+(trial&1 ? 0x50:0x5c)),{},{Obj()}); }
    void Add(int t,Rect2i r) { Invoke(1,{U(t),P(&r)}); }
    void Add(int t,Vector3 p,Point size) { Invoke(2,{U(t),P(&p),P(&size)}); }
    U Checks(U t,Vector3 p,Point s,Rect2i r,Rect2f f) {
        U result=Invoke(5,{P(&r),t})&1;
        result|=(Invoke(6,{P(&p),P(&s),t})&1)<<1;
        result|=(Invoke(8,{t,P(&r)})&1)<<2;
        result|=(Invoke(9,{t,P(&p),P(&s)})&1)<<3;
        return result|((Invoke(11,{t,P(&f)})&1)<<4);
    }
    void MeasureDistances(Point a,Point b) {
        Measure(CallF(0x5ec330,{0,P(&a)}));
        Measure(CallF(0x5ec3b0,{0,P(&a),P(&b)}));
    }
    void Nearest(Point p,float radius,U t) {
        Point out{123,-123};
        U bits;
        std::memcpy(&bits,&radius,4);
        auto ok=Invoke(10,{P(&p),P(&out),bits,t})&255;
        Result(ok,out);
    }
    void Visible(const View& view,Field h,U filter) {
        planes32::Frustum f;
        f.planes.InsertRange(f.planes.mStart,view.planes,view.planes+view.count);
        f.Rebuild();
        Entry storage[4]{{{1,2,3,4},-1}};
        struct Fast { Entry *begin,*end,*cap,*original; };
        Fast dst{storage,storage+1,storage+4,storage};
        Invoke(7,{P(&f),P(&h),P(&dst),filter});
        std::printf(" [%u/%u]",U(dst.end-dst.begin),U(dst.cap-dst.begin));
        for (auto p=dst.begin;p!=dst.end;++p) Emit(*p);
        Entry extras[2]{{{-1,4,7,8},2},{{5,6,7,8},1}};
        for (int i=0;i<4;++i) {
            auto at=i%2 ? dst.end-1 : dst.begin;
            Call(0x5ea3e0,{P(&dst)},{P(at),P(extras),P(extras+2)});
        }
        for (auto p=dst.begin;p!=dst.end;++p) Emit(*p);
        if (dst.begin!=storage) Call(0xefe003,{},{P(dst.begin)});
    }
    U Count() { return Call(Slot(indexed,1),{0,indexed},{Vector()}); }
    void Resize(U n) {
        if (trial%2) Call(Slot(indexed,2),{0,indexed},{Vector(),n});
        else Call(0x5ea260,{},{Vector(),n});
    }
    Entry At(U i) {
        U item[2]{};
        Call(Slot(indexed,0),{0,indexed},{P(item),Vector(),i});
        Check(item[1]==deposit && item[0]==Word(Vector()+4)+20*i);
        U direct[2]{};
        Check(Call(0x5eb050,{item[0],0,0,0,P(direct)})==P(direct));
        Check(item[0]==direct[0] && item[1]==direct[1]);
        return *reinterpret_cast<Entry*>(item[0]);
    }
    void Dump() {
        U n=Count();
        U v=Lookup(0x153bfc8);
        U object[]{Vector(),v};
        stats32::Text label{};
        Call(Slot(v,4),{0,v},{P(&label),P(object)});
        std::string text(label.c_str(),label.size);
        std::printf("%s ",text.substr(text.rfind(", size=")).c_str());
        Call(0x4034a0,{0,P(&label)});
        U copy[4]{};
        Check(Call(0x5eb520,{},{P(copy),Vector()})==P(copy));
        Check(copy[2]-copy[1]==20*n);
        if (n) {
            Check(copy[1]!=Word(Vector()+4));
            Check(!std::memcmp(reinterpret_cast<void*>(copy[1]),reinterpret_cast<void*>(Word(Vector()+4)),n*20));
        }
        Call(0x5e9db0,{0,0,0,0,P(copy)});
        Check(!copy[1] && !copy[2] && !copy[3]);
        std::printf(" [%u]",n);
        for (U i=0;i<n;++i) Emit(At(i));
    }
    void Save(FILE* file) {
        bvser32::Writer a(file);
        if (trial%4) a.Write(Lookup(0x153bfc8),reinterpret_cast<void*>(Vector()));
        else a.Write(resources,reinterpret_cast<void*>(Obj()));
    }
    void Load(FILE* file) {
        bvser32::Reader a(file);
        U wrappers[]={0,0x5eaf80,0x5eb7f0,0x5ebf30};
        if (trial%4) Call(wrappers[trial%4],{0,0,0,0,P(&a)},{Obj()});
        else a.Read(resources,reinterpret_cast<void*>(Obj()));
    }
};
} // namespace deposits

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return deposits::Run<deposits::Original>(argc,argv,"deposits32.tmp");
}
