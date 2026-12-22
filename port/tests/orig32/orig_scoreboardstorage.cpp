#include "custom_ai_options.h"
#include "session_storage.h"
#include "vector_length.h"
#include "../scoreboardstorage_fixture.h"

namespace scoreboardstorage {
using bvser32::Word;
using customaioptions::Tree;
struct Original {
    U players[limit]{},order[4]{},index[3]{},timers[3]{},mode;
    Tree ids{P(index),0xc0b590,0xc0bea0,0xc0d700,0xc0d760,0xc0d960,0xc0d940};
    Tree times{P(timers),0xc0b810,0xc0c470,0xc0d7f0,0xc0d850,0xc0dc30,0xc0dc10};
    explicit Original(U i):mode(i) {
        for (U j=0;j<limit;++j) players[j]=j+1;
        Call(0xc0af00,{P(order)});
        Check(!order[1] && !order[2] && !order[3]);
        Check(Call(0xc0b000,{},{ids.object})==ids.object);
        Check(Call(0xc0b190,{},{times.object})==times.object);
        Check(!Count() && ids.Begin()==ids.End() && times.Begin()==times.End());
    }
    ~Original() {
        Call(0xc0af10,{0,0,0,0,P(order)});
        Check(!order[1] && !order[2] && !order[3]);
        if (mode&1) Call(0xc0b0d0,{ids.object});
        else Call(0xc07930,{},{ids.object});
        if (mode%3==2) Call(0xc079f0,{},{times.object});
        else Call(mode%3?0xc0b260:0xc0b970,{times.object});
        Check(!Count() && !ids.End() && !times.End());
    }
    U Count() const { Check(ids.Size()==times.Size());return ids.Size(); }
    static U Token(U p) { return p?Word(p):0; }
    void Set(int key,U j,float interval) {
        U p=Call(0xc0b060,{ids.object,P(&key)});
        U t=Call(0xc0b1f0,{times.object,0,0,0,0,P(&key)});
        Entry(key,Token(Word(p)),Word(t));
        Word(p)=P(players+j);
        Word(t)=Bits(interval);
    }
    void Emit(U p,U t) const {
        Check(Word(p+12)==Word(t+12));
        Entry(int(Word(p+12)),Token(Word(p+16)),Word(t+16));
    }
    void Hint(U hint,int key,U j,float interval) {
        U player[]{U(key),P(players+j)},timer[]{U(key),Bits(interval)};
        U p=ids.Insert(hint,P(player));
        U t=times.Insert(hint,P(timer));
        Emit(p,t);
    }
    void InsertOrder(U j,U at,U from,bool null) {
        U player=null?0:P(players+j);
        U source=from<j?order[1]+4*from:P(&player);
        if (at==j && (mode+j)%2) Call(0xc0af80,{0,0,P(order),0,0,source});
        else Call(0xc0baa0,{},{P(order),order[1]+4*at,source});
        U size=Call(0xc0af60,{0,P(order)});
        Check(size==j+1 && order[2]==order[1]+4*size && order[3]>=order[2]);
        Size(size,(order[3]-order[1])/4);
    }
    void Order() const {
        U begin=0,end=0;
        for (U f:{0xc0aee0,0xc0af40}) Check(Call(f,{P(&begin),P(order)})==P(&begin) && begin==order[1]);
        for (U f:{0xc0aef0,0xc0af50}) Check(Call(f,{P(&end),P(order)})==P(&end) && end==order[2]);
        if (begin!=end) {
            U previous=end;
            Call(0xc0e9c0,{P(&previous)});
            Check(previous+4==end);
        }
        for (U p=begin;p!=end;p+=4) {
            Check(Call(0xc0af70,{P(order),0,(p-begin)/4})==p);
            Item(Token(Word(p)));
        }
    }
    static void Rotate(const Tree& tree,U left,U right) {
        auto root=Word(tree.End()+4);
        if (root==tree.End() || Word(root+8)==tree.End()) return;
        auto pivot=Word(root+8);
        Call(left,{0,root},{tree.object});
        Check(Word(tree.End()+4)==pivot && Word(pivot)==root && Word(root+4)==pivot);
        Call(right,{0,pivot},{tree.object});
        Check(Word(tree.End()+4)==root && Word(root+8)==pivot && Word(pivot+4)==root);
    }
    void Dump() const {
        Rotate(ids,0xc0cb90,0xc0cbf0);
        Rotate(times,0xc0d4b0,0xc0d510);
        std::printf(" size%u",Count());
        U t=times.Begin();
        ids.Each([&](U p) {
            Emit(p,t);
            U back=t;
            t=times.Step(t,times.next);
            Check(times.Step(t,times.prev)==back);
        });
        Check(t==times.End());
        times.Each([](U) {});
    }
    void Erase(U first,U last) {
        U p=ids.Erase(first,last);
        U t=times.Erase(first,last);
        Check((p==ids.End())==(t==times.End()));
        if (p==ids.End()) std::printf(" end");
        else Emit(p,t);
    }
    static void Limits() {
        Check(Call(0xc0ba80)==0x3fffffff);
        U p=Call(0xc0bd20,{0,5});
        Check(p);
        U value=7;
        Check(Call(0xc0b4e0,{0,0,P(&value),0,5,p})==p+20);
        for (U k=0;k<5;++k) Check(Word(p+4*k)==value);
        Call(0xc0bd10,{p});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        vector32::expectedMessage="map/set<T> too long";
        for (U fn:{0xc0bf90,0xc0c560}) {
            U full[]{0,0,0x1ffffffe};
            vector32::captured=false;
            Call(fn,{0,0,0,0,0,P(full)},{0,1,0});
            Check(vector32::captured);
            std::puts(vector32::expectedMessage);
        }
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        vector32::expectedMessage="vector<T> too long";
        vector32::captured=false;
        Call(0xc0bc80);
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace scoreboardstorage
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    customaioptions::MapCleanup(0xc0cc40,0xc0ccc7);
    customaioptions::MapCleanup(0xc0cce0,0xc0cd58);
    customaioptions::MapCleanup(0xc0d560,0xc0d5e7);
    customaioptions::MapCleanup(0xc0d600,0xc0d67c);
    // The two zero-flag vector catches share the rethrow instruction.
    // Only the fresh-allocation case has a new block to release.
    using vector32::Read;
    using scoreboardstorage::Check;
    auto info=Read(Read(0xc0baa0+6)+1),block=Read(info+16);
    Check(Read(info)==0x19930522 && Read(info+12)==2);
    for (unsigned address:{0xc0bbbd,0xc0bbc9}) {
        auto entry=Read(block+16);
        Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
        Check(Read(entry+12)==address);
        block+=20;
    }
    storage32::Calls(0xc0bbc1,0xbbc8a0);
    storage32::Calls(0xc0bbcd,0xf0dc2a);
    return scoreboardstorage::Run<scoreboardstorage::Original>(argc,argv);
}
