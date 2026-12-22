#pragma once
#include "bvser.h"
#include "statvalues.h"
#include "vector_unwind.h"
#include "../customaioptions_fixture.h"
#include <algorithm>

namespace customaioptions {
using bvser32::Word;
inline U StringCall(U fn,U owner,const std::string& text) {
    stats32::Text value{};
    value.capacity=15;
    Call(0x405770,{0,P(&value)},{P(text.data()),U(text.size())});
    U words[7];
    std::memcpy(words,&value,sizeof(words));
    // The original by-value callee owns the transient string buffer.
    return Call(fn,{},{owner,words[0],words[1],words[2],words[3],words[4],words[5],words[6]});
}

// These map operations use a zero-flag catch-all instead of the vector
// helper's 0x40 entry. Check its release target and immediate rethrow.
inline void MapCleanup(U operation,U handler,U release=0xbbc8a0) {
    using vector32::Read;
    Check((Read(operation)&0xffffff)==0xec8b55 && (Read(operation+3)&0xffffff)==0x68ff6a);
    U thunk=Read(operation+6);
    Check((Read(thunk)&255)==0xb8);
    U info=Read(thunk+1);
    Check(Read(info)==0x19930522 && Read(info+12)==1);
    U block=Read(info+16),entry=Read(block+16);
    Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
    Check(Read(entry+12)==handler);
    bool released=false;
    for (U pc=handler;pc<handler+48;++pc) {
        if ((Read(pc)&255)!=0xe8) continue;
        U target=pc+5+Read(pc+1);
        if (target==release) released=true;
        if (target==0xf0dc2a) { Check(released && Read(pc-4)==0x006a006a);return; }
    }
    Check(false);
}

struct Tree {
    U object,insert,erase,prev,next,minimum,maximum;
    U Size() const { return Word(object+8); }
    U End() const { return Word(object+4); }
    U Begin() const { return Word(End()); }
    U Step(U p,U fn) const { Call(fn,{0,0,P(&p)});return p; }
    U At(U n) const {
        U p=Begin();
        for (U i=0;i<n;++i) p=Step(p,next);
        return p;
    }
    U Insert(U where,U value) const {
        U result=0;
        Check(Call(insert,{object,0,0,0,P(&result)},{At(where),value})==P(&result));
        return result;
    }
    U Erase(U first,U last) const {
        U result=0,stop=At(last);
        Check(Call(erase,{0,0,0,0,object,P(&result)},{At(first),stop})==P(&result));
        Check(result==stop);
        return result;
    }
    template<class F> void Each(F emit) const {
        U head=End(),node=Begin(),back=head;
        if (Size()) {
            Check(Call(minimum,{Word(head+4)})==node);
            Check(Call(maximum,{Word(head+4)})==Word(head+8));
        }
        for (U i=0;i<Size();++i) {
            Check(node!=head);
            emit(node);
            back=node;
            node=Step(node,next);
            Check(Step(node,prev)==back);
        }
        Check(node==head);
    }
    void Dump() const {
        Each([](U n) { Entry(Word(n+12),Word(n+16)); });
    }

    static Tree Floats(U p) { return {p,0xc3ce60,0xc3e500,0xc422d0,0xc42330,0xc3e870,0xc3e850}; }
    static Tree Integers(U p) { return {p,0xc3d410,0xc3f0a0,0xc42470,0xc424d0,0xc42e80,0xc42e60}; }
};
} // namespace customaioptions