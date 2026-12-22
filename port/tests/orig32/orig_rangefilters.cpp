#include "range_renderer.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../rangefilters_fixture.h"

namespace rangefilters {
using bvser32::Word;
struct Original : range32::Renderer {
    U trial;
    U helpers[4]{};
    explicit Original(U i):trial(i) {
        Check(!Size() && !Word(address+12) && Word(address+0x160)==~0u);
    }
    void Define(const std::string& name,const Values& v,bool wrapper) {
        stats32::Text text{};
        Init(text,name);
        U first=P(v.words.data()),last=first+v.words.size()*4;
        U category[]{v.helper?P(helpers+v.helper):0,0,v.first,0,first,last,last,first};
        if (wrapper) {
            Word(0x18ca588)=address-0x1a0;
            Call(0xa04df0,{U(v.cutout),P(v.inner)},
                 {P(&text),P(category),v.normal,v.selected,v.rollover,P(v.outer)});
            Word(0x18ca588)=0;
        } else {
            Call(0x9f1420,{0,P(v.outer),P(category)},
                 {address,P(&text),v.normal,v.selected,v.rollover,P(v.inner),U(v.cutout)});
        }
        Call(0x4034a0,{0,P(&text)});
    }
    void Record(U p) {
        U helper=Word(p+32);
        Report(Name(p),helper?(helper-P(helpers))/4:0,Word(p+40),
               reinterpret_cast<U*>(Word(p+48)),reinterpret_cast<U*>(Word(p+52)),
               reinterpret_cast<float*>(p+72),Word(p+136)&255);
    }
    void Filters() {
        U node=Word(Head());
        for (U i=0;i<Word(address+12);++i) {
            Check(node!=Head() && Name(node+16)==Name(node+48));
            Record(node+48);
            Call(0x9f5040,{0,0,P(&node)});
        }
        Check(node==Head());
        for (U i=Word(address+12);i;) {
            Call(0x9f5ce0,{0,0,P(&node)});
            Check(node==Filter(--i));
        }
    }
    void Active() {
        Print(Size());
        Print((Word(address+28)-At(0))/0x90);
        for (U j=0;j<Size();++j) Record(At(j));
    }
    void Insert(U at,U alias) {
        U out=0;
        Call(0x9f3700,{0,0,0,0,0,address+0x10},{P(&out),At(at),At(alias)});
        Check(out==At(at));
    }
    void Erase(U first,U last) {
        U out=0,end=Filter(last);
        Call(0x9f4080,{0,0,0,0,address+4},{P(&out),Filter(first),end});
        Check(out==end);
    }
    void Copies() {
        U source=Filter(trial%12);
        alignas(8) U copy[0x90/4]{},pair[0xb0/4]{},result[2]{};
        Call(trial&1?0x9f69c0:0x9f6b10,{0,0,0,0,0,source+48},{P(copy)});
        Check(Call(0x9f3d50,{0,0,0,0,0,P(copy)},{P(pair),source+16})==P(pair));
        Check(Call(0x9f3f70,{},{address+4,P(result),P(pair)})==P(result));
        Check(result[0]==source && !result[1]);
        Record(P(pair)+32);
        if (trial&2) Call(0x9f33c0,{0,0,0,0,0,P(pair)});
        else {
            Call(0x9f16f0,{0,0,0,0,P(pair)+32});
            Call(0x9f3410,{0,0,0,0,P(pair)});
        }
        Call(0x9f43e0,{0,P(copy)+0x90},{P(copy)});
    }
    static void __thiscall Drop(U* self) { std::printf("release %u ",self[3]); }
    static void __thiscall Finish(U*) {}
    void Release() {
        U table[]{0,P(reinterpret_cast<void*>(Drop)),P(reinterpret_cast<void*>(Finish))};
        U blocks[38][4]{};
        auto set=[&](U i,U offset) {
            blocks[i][0]=P(table);
            blocks[i][1]=blocks[i][2]=1;
            blocks[i][3]=i;
            if (offset==0x158) Word(address+offset)=P(blocks[i]);
            else Word(address+offset+4)=P(blocks[i]);
        };
        for (U i=0;i<32;++i) set(i,0x48+i*8);
        set(32,0x2c);set(33,0x34);set(34,0x3c);set(35,0x158);
        Word(address+32)=333;Word(address+36)=75;Word(address+40)=31;Word(address+68)=22;
        if (trial%4>=2) {
            Call(0x9f12a0,{},{address});
            Call(0x9f12a0,{},{address});
            Check(!Word(address+32) && !Word(address+36));
            Check(Word(address+40)==31 && Word(address+68)==22);
        } else {
            set(36,0x148);set(37,0x150);
        }
        if (trial%4>=2) {
            Call(0x9f2e80,{0,0,0,0,address+16});
            Check(!Word(address+20) && !Word(address+24) && !Word(address+28));
            Call(trial%2?0x9f0470:0x9f2db0,{address+4});
            Check(!Head() && !Word(address+12));
            address=0;
        } else {
            if (trial&1) Call(0x9f0450,{0,address},{0});
            else Call(0x9f04a0,{0,address});
            address=0;
        }
    }
    static void Limits() {
        vector32::Cleanup(0x9f4400,{0x9f45b4,0x9f46a1});
        vector32::Cleanup(0x9f5660,{0x9f56e1});
        vector32::Cleanup(0x9f66e0,{0x9f673b});
        vector32::Cleanup(0x9f6bf0,{0x9f6c4d});
        Check(vector32::Read(0x9f415b)==0x1745d16);
        Check(!std::strcmp(reinterpret_cast<const char*>(vector32::Read(0x9f416b)),
                           "map/set<T> too long"));
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x9f4740);
        Check(vector32::captured);
    }
};
} // namespace rangefilters

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    range32::Prepare();
    return rangefilters::Run<rangefilters::Original>(argc,argv);
}
