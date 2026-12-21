#include "neural.h"
#include "vector_unwind.h"
#include "../neuralrows_fixture.h"

namespace neuralrows {
using bvser32::Word;
struct Original {
    Vector m;
    U p=P(&m);
    bool copy=false;
    Original()=default;
    Original(const Original& other):copy(true) {
        Check(Call(0x66b470,{0,other.p},{p})==p);
    }
    ~Original() {
        Call(copy?0x669290:0x668b40,{0,0,0,0,p});
        Check(!m.begin && !m.end && !m.capacity);
    }
    static void Setup() {
        bvser32::Redirect();
        vector32::LengthError(0x669d90);
        vector32::Cleanup(0x6692d0,{0x669446,0x6694fd});
        vector32::Cleanup(0x669b90,{0x669c71});
        vector32::Cleanup(0x66b470,{0x66b4f1});
        vector32::Cleanup(0x66bc10,{0x66bc68});
        vector32::Cleanup(0x66c700,{0x66c775});
        vector32::Cleanup(0x66c7d0,{0x66c849});
        vector32::Cleanup(0x66cde0,{0x66ce3e});
        vector32::Cleanup(0x66ce70,{0x66cec8});
    }
    U At(U i) const { return m.begin+16*i; }
    void Reserve(U n) {
        Call(0x669b90,{0,p},{n});
        Check((m.capacity-m.begin)/16>=n);
    }
    void Insert(U index,U count,const Row& row) {
        Vector value(row);
        Call(0x6692d0,{},{p,At(index),count,P(&value)});
        Call(0x66c050,{0,0,0,0,P(&value)});
    }
    void Resize(U n) { Call(0x668b80,{0,p},{n,0,0,0,0}); }
    void Erase(U first,U last) {
        U it=0;
        Check(Call(0x669200,{0,0,0,0,0,p},{P(&it),At(first),At(last)})==P(&it));
        Check(it==At(first));
    }
    void Layout() const {
        Print((m.end-m.begin)/16);
        for (U i=m.begin;i<m.end;i+=16) DumpFloats(i);
    }
    void Change(U row,float v) {
        if (Word(At(row)+4)!=Word(At(row)+8)) Word(Word(At(row)+4))=Bits(v);
    }
    void Assign(const Original& other) { Check(Call(0x66b510,{p},{other.p})==p); }
    void Swap(Original& other) { Call(0x66ad80,{p,0,other.p}); }
    void MoveToEmpty() {
        Original dest;
        dest.Reserve((m.end-m.begin)/16);
        dest.m.end=Call(0x66bba0,{0,0,dest.m.begin},{m.begin,m.end});
        Check(dest.m.end-dest.m.begin==m.end-m.begin);
        dest.Layout();
        Layout();
    }
    static void CopyRow(const Row& source) {
        Vector row(source),first,second;
        Call(0x66c000,{0,P(&row)},{P(&first)});
        Call(0x66ca60,{0,P(&first)},{P(&second)});
        Check(first.begin!=row.begin && second.begin!=first.begin);
        Word(first.begin)=Bits(source.front()+1);
        Call(0x66b1a0,{P(&first),0,P(&second)});
        for (auto* r:{&first,&second,&row}) {
            for (U index:{0u,U(source.size()-1)}) {
                U value=0;
                Call(0x66ab00,{P(&value),P(&r->begin)},{index});
                Check(value==r->begin+4*index);
                Print(Word(value));
            }
            Call(0x66c050,{0,0,0,0,P(r)});
            Check(!r->begin && !r->end && !r->capacity);
        }
    }
};
} // namespace neuralrows

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return neuralrows::Run<neuralrows::Original>(argc,argv);
}