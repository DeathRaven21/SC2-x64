#include "bvser.h"
#include "../uiframevec_fixture.h"

namespace uiframevec {
using bvser32::Word;
struct Original {
    U slots[3]{0,P(reinterpret_cast<void*>(Dispose)),P(reinterpret_cast<void*>(Release))};
    U tags[8]{};
    struct Owner { U table,strong,weak,id; } owners[6]{};
    struct Slot { U target,owner; } entries[60]{},keep[6]{};
    U data[8]{},v=P(data);
    static void __thiscall Dispose(Owner* p) {
        Check(!p->strong && p->weak==1);
        std::printf("-%u",p->id);
    }
    static void __thiscall Release(Owner* p) { Check(!p->strong && !p->weak); }
    explicit Original(const Trial& t) {
        Call(0xa4e6e0,{v,v+16});
        for (U i=1;i<6;++i) {
            owners[i]={P(slots),1,1,i};
            keep[i]={P(tags+i),P(&owners[i])};
        }
        for (U i=0;i<60;++i) {
            auto r=t.refs[i];
            Call(0xa4e350,{P(entries+i)});
            if (r.target) entries[i].target=P(tags+r.target);
            if (r.owner) {
                entries[i].owner=P(owners+r.owner);
                ++owners[r.owner].strong;
            }
        }
    }
    void Fill(U n) { for (U i=0;i<n;++i) Call(0xa4e2e0,{v,0,P(entries+i)}); }
    void Insert(U at,U n) {
        Call(0xa4e5b0,{v},{Word(v)+at*8,P(entries+24),P(entries+24+n)});
    }
    void Backward(U end,U count,bool odd) {
        U dst=Word(v)+8*end;
        Check(Call(odd?0xa4f6b0:0xa4f6e0,{},{P(entries),P(entries+count),dst})==dst-8*count);
    }
    void Print() const {
        U size=(data[1]-data[0])/8;
        std::printf("%u/%u %u ",size,Call(0xa4eb50,{0,v}),Call(0xa4e2a0,{v})&255);
        for (U i=0;i<size;++i) {
            U cell=data[0]+i*8,p=Call(0xa4e320,{cell}),owner=Word(cell+4);
            Check(Call(0xa4e330,{cell})==(p?0:~0u) && (Call(0xa4e340,{0,cell})&255)==!p);
            std::printf("%u.%u ",p?(p-P(tags))/4:0,owner?Word(owner+4):0);
        }
        for (U i=1;i<6;++i) std::printf("%u ",owners[i].strong);
    }
    void Close(U n) {
        Call(0xa4e720,{P(entries)},{P(entries+60)});
        for (auto& owner:keep) Call(0xa4eb00,{0,0,0,0,0,P(&owner)});
        U dtor[]{0xa4e270,0xa4e2b0,0xa4e6f0};
        Call(dtor[n%3],{0,0,0,0,v});
        Check(Word(v)==v+16 && Word(v+4)==Word(v) && Call(0xa4eb50,{0,v})==2);
        for (U i=1;i<6;++i) Check(!owners[i].strong && !owners[i].weak);
    }
};
} // namespace uiframevec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return uiframevec::Run<uiframevec::Original>(argc,argv);
}