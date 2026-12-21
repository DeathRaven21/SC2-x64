#include "orig32.h"
#include "../vformatobj_fixture.h"

static void Tables() {
    for (U i=0; i<count; ++i) {
        decl[i]=reinterpret_cast<const D3DVERTEXELEMENT9*>(Call(0xbad560,{i}));
        elements[i]=reinterpret_cast<const D3D10_INPUT_ELEMENT_DESC*>(Call(0xbb8cc0,{i}));
        lengths[i]=Call(0xbb8cd0,{i});
    }
    for (U i=0; i<260; ++i) {
        U f=i>=256 ? ~U(i-256) : i;
        floats::Print(Call(0xbad4c0,{f}));
        floats::Print(Call(0xbb8be0,{f}));
    }
    std::putchar('\n');
}
struct Object {
    U vf, index, pad, begin, end, cap, native;
    void Dump(bool d3d10,U refs=0) const {
        Check(vf==(d3d10 ? 0x13a7d18u : 0x13a77ecu));
        Check(native==Call(d3d10 ? 0xbb8cb0 : 0xbad550,{P(this)}));
        Print(refs,index,reinterpret_cast<void*>(native),d3d10,reinterpret_cast<U*>(begin),(end-begin)/4);
    }
    void Destroy() {
        Check(Call(*reinterpret_cast<U*>(vf),{0,P(this)},{0})==P(this));
        Check(vf==0x13a77e4 && !native && !begin && !end && !cap && index==18);
    }
};
static_assert(sizeof(Object)==0x1c);
struct Ref {
    Object* ptr;
    U* control;
    void Dump(bool d3d10) const { ptr->Dump(d3d10,control[1]); }
    void Drop() { Call(0x432e60,{0,P(this)}); }
};
static void Direct(bool d3d10,U next) {
    Object obj;
    Check(Call(d3d10 ? 0xbb89c0 : 0xbad1f0,{P(&obj)})==P(&obj));
    obj.Dump(d3d10);
    obj.Destroy();
    const auto name=[=](U i){ return d3d10 ? P(handles10+i) : P(handles9+i); };
    Check(Call(d3d10 ? 0xbb8a00 : 0xbad230,{},{P(&obj),type,name(type)})==P(&obj));
    obj.Dump(d3d10);
    U reset=d3d10 ? 0xbb8ae0 : 0xbad310;
    Call(reset,{next},{P(&obj),flags&16 ? 0 : name(next)});
    obj.Dump(d3d10);
    Call(d3d10 ? 0xbb8c90 : 0xbad530,{0,0,0,0,P(&obj)});
    obj.Dump(d3d10);
    Call(reset,{type},{P(&obj),0});
    obj.Dump(d3d10);
    if (flags&64) {
        // Exercise the common vector cleanup separately from the deleting thunk.
        Call(0xbad1a0,{0,P(&obj)});
        Check(obj.vf==0x13a77e4 && !obj.begin && !obj.end && !obj.cap);
    } else {
        obj.Destroy();
    }
}
static void Exercise(U next,U hold) {
    U raw=flags&128 ? P(handles9+type) : 0;
    Call(0xbad570,{0,0,0,0,P(&raw)});
    Check(!raw);
    Direct(false,next);
    Direct(true,next);
    U device9[0x13c/4]{0x13a71d4},device10[0x13c/4]{0x13a79b4};
    device9[0x9c/4]=P(&dev9);
    device10[0xd4/4]=P(&dev10);
    device10[0xd8/4]=P(&effect);
    auto get=[&](bool d3d10,U i) {
        Ref result{};
        Check(Call(d3d10 ? 0xbb1200 : 0xb9c6f0,{0,d3d10 ? P(device10) : P(device9)},
                   {P(&result),i})==P(&result));
        auto* vt=reinterpret_cast<U*>(result.control[0]);
        Check(!Call(vt[3],{0,P(result.control)},{0}));
        return result;
    };
    U cache=P(device9+0xb4/4);
    Call(0xb9ff50,{cache});
    Call(0xb9f0c0,{},{P(device9)});
    Ref held=get(false,hold);
    for (U i=0; i<count; ++i) {
        Ref result=get(false,i);
        Check((result.ptr==held.ptr)==(i==hold));
        Check(Call(0xba0080,{cache,0,i})==device9[0xb8/4]+8*i);
        result.Dump(false);
        result.Drop();
    }
    Call(0xb9ff60,{0,0,0,0,cache});
    held.Dump(false);
    held.Drop();
    auto first=get(true,type);
    auto second=get(true,type);
    Check(first.ptr!=second.ptr);
    first.Dump(true);
    second.Dump(true);
    second.Drop();
    first.Drop();
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
