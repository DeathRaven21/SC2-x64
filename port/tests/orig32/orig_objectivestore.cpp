#include "blueprint.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../objectivestore_fixture.h"

namespace objectivestore {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
inline void Read(U node) {
    auto name=reinterpret_cast<const stats32::Text*>(node+16);
    Target(int(Word(node+12)),name->c_str(),Word(node+72),Byte(node+76)!=0);
}
struct Original {
    U v[4]{},queue[3]{},tree[3]{};
    U variant;
    explicit Original(U i):variant(i) {
        v[1]=v[2]=v[3]=1;
        Call(0xbf4150,{P(v)});
        Check(!v[1] && !v[2] && !v[3] && !Call(0xbf4670,{P(v)}));
        Call(0xbf4240,{0,0,0,0,P(queue)});
        if (i%3==0) Call(0xbf3f40,{},{P(tree)});
        else Call(i%3==1?0xbf4480:0xbf4c90,{0,0,0,0,P(tree)});
    }
    ~Original() {
        Call((variant&1)?0xbf4080:0xbf4620,{P(tree)});
        Call((variant&2)?0xbf4260:0xbf4900,{P(queue)});
        Call((variant&4)?0xbf4160:0xbf4750,{0,0,0,0,P(v)});
        Check(!tree[1] && !tree[2] && !queue[1] && !queue[2] && !v[1] && !v[2] && !v[3]);
    }
    void Insert(U pos,U id) {
        // Pointer payloads are opaque. Their ordinal substitutes for the
        // address shared by the vector and notification queue.
        if (id&1) Call(0xbf42d0,{P(&id)},{P(queue)});
        else Call(0xbf4810,{0,P(&id)},{P(queue),queue[1]});
        if ((id&1) && pos==(v[2]-v[1])/4)
            Call(0xbf41c0,{0,0,P(v),0,0,P(&id)});
        else if (id%3) {
            U inserted=0;
            Check(Call(0xbf4690,{0,0,P(&id),0,0,P(v)},{P(&inserted),v[1]+4*pos})==P(&inserted));
            Check(inserted==v[1]+4*pos && Word(inserted)==id);
        } else Call(0xbf4f20,{},{P(v),v[1]+4*pos,P(&id)});
    }
    void Emplace(int key,U tag) {
        U node[26]{},out=0;
        auto text=Name(tag);
        node[3]=U(key);
        Call(0xbec640,{},{P(node+4)});
        Call(0x405770,{0,P(node+4)},{P(text.c_str()),U(text.size())});
        node[18]=tag;
        Byte(P(node+19))=tag%2!=0;
        U copy[26]{};
        Check(Call(0xbf49c0,{0,0,0,0,0,P(node+4)},{P(copy+3),P(node+3)})==P(copy+3));
        Check(copy[3]==U(key) && copy[18]==tag && Byte(P(copy+19))==tag%2);
        // An end hint forces the general insertion path when the key
        // precedes the rightmost node or repeats a previous key.
        Call(0xbf44b0,{P(tree),0,0,0,P(&out)},{tree[1],P(copy+3)});
        if (tag%3==2) Check(Call(0xbf5eb0,{0,0,0,0,P(copy)})==P(copy));
        else Call(tag%3?0xbf5b60:0xbf5e90,{P(copy)});
        if (tag%2) Call(0xbf43b0,{},{P(node+3)});
        else Call(0xbf5ec0,{},{P(node)});
        Check(out && out!=tree[1]);
        Read(out);
    }
    void Bounds(int key) const {
        U lower=0;
        Check(Call(0xbf45e0,{P(&lower),P(tree)},{P(&key)})==P(&lower));
        Check(lower==Call(0xbf4e60,{P(tree),0,P(&key)}));
        std::printf(" lower %d",lower==tree[1]?9999:int(Word(lower+12)));
    }
    void Trim(U offset) {
        U out=0;
        if (!queue[2]) {
            Check(Call(0xbf4840,{0,0,0,0,P(queue),P(&out)},{queue[1]})==P(&out));
            Check(!queue[2] && out==queue[1]);
        } else {
            U node=Word(queue[1]);
            while (offset--) node=Word(node);
            U expected=Word(node);
            Check(Call(0xbf4840,{0,0,0,0,P(queue),P(&out)},{node})==P(&out));
            Check(out==expected);
            std::printf(" next %d",out==queue[1]?-1:int(Word(out+8)));
        }
    }
    void Clear() { Call(0xbf5760,{P(tree)}); }
    U Size() const { return tree[2]; }
    U At(U i) const {
        U node=Word(tree[1]);
        while (i--) Call(0xbf5400,{0,0,P(&node)});
        return node;
    }
    void Erase(U first,U last) {
        U out=0,end=At(last);
        Call(0xbf4bd0,{0,0,0,0,P(tree),P(&out)},{At(first),end});
        Check(out==end);
    }
    // Iterators in the original fixture are single words. Compare against
    // these container boundaries, never against pointer bits from x64.
    static void Iterator(U entry,U owner,U value) {
        U it=0;
        Check(Call(entry,{P(&it),owner})==P(&it) && it==value);
    }
    void Iterators() const {
        Iterator(0xbf40b0,P(tree),Word(tree[1]));
        Iterator(0xbf40c0,P(tree),tree[1]);
        Check(Call(0xbf40d0,{P(tree)})==tree[2]);
        Check(Call(0xbf40e0,{0,P(tree)})==U(!tree[2]));
        Check(Call(0xbf4610,{P(tree)})==tree[1]);
        Check(Call(0xbf5800,{P(tree)})==tree[1]+4);
        Check(Call(0xbf4e90,{P(tree)})==tree[1]+8);
        Iterator(0xbf4280,P(queue),Word(queue[1]));
        Iterator(0xbf4800,P(queue),queue[1]);
        Check(Call(0xbf4290,{P(queue)})==queue[2]);
        U first=Word(queue[1]);
        if (first!=queue[1]) {
            Check(Call(0xbf4360,{P(&first)})==first+8);
            Check(Call(0xbf4970,{P(&first)})==first+8);
            U a=first,b=first,previous=0;
            Call(0xbf53b0,{P(&previous),0,P(&a)});
            Call(0xbf59f0,{P(&b)});
            Check(previous==first && a==Word(first) && b==a);
        }
        Iterator(0xbf4190,P(v),v[1]);
        Iterator(0xbf41a0,P(v),v[2]);
        Check(Call(0xbf41b0,{0,P(v)})==U(v[1]==v[2]));
        Check(Call(0xbf4670,{P(v)})==(v[3]-v[1])/4);
        U length=(v[2]-v[1])/4,it=v[1];
        Check(Call(0xbf4340,{P(&it)})==it && Call(0xbf49b0,{P(&it)})==it);
        Check(Call(0xbf5390,{P(v+2),P(v+1)})==length);
        Call(0xbf5380,{P(&it),P(v+1)},{length});
        Check(it==v[2]);
        Call(0xbf59e0,{P(&it),0u-length});
        Check(it==v[1]);
        Call(0xbf5b80,{P(&it),length});
        Check(it==v[2]);
        if (length) {
            it=v[1];
            Call(0xbf4350,{P(&it)});
            Check(it==v[1]+4);
        }
    }
    static void Node(U node,U next) {
        Check(Call(0xbf53c0,{P(&node)})==node);
        Check(Call(0xbf4370,{P(&node)})==node+12);
        Check(Call(0xbf4990,{P(&node)})==node+12);
        Check(Call(0xbf4470,{node})==node+12 && Call(0xbf4b00,{node})==node+12);
        Check(Call(0xbf47f0,{node})==node+4 && Call(0xbf4ae0,{node})==node+4);
        Check(Call(0xbf4af0,{node})==node+8 && Call(0xbf51f0,{node})==node+8);
        Check(Call(0xbf5450,{node})==node+100 && Call(0xbf4ac0,{node})==node+101);
        U prior=0,after=node;
        Check(Call(0xbf5a10,{0,0,P(&after),0,P(&prior)})==P(&prior) && prior==node);
        Check(after==next && Call(0xbf4390,{P(&after),0,P(&next)})==1);
        Check(Call(0xbf43a0,{P(&after),0,P(&node)})==1);
        for (auto op:{0xbf4380u,0xbf49a0u}) {
            U copy=node;
            Check(Call(op,{0,0,0,0,P(&copy)})==P(&copy) && copy==next);
        }
        for (auto op:{0xbf53f0u,0xbf5a00u}) {
            U copy=next;
            Check(Call(op,{0,0,0,0,P(&copy)})==P(&copy) && copy==node);
        }
    }
    void Dump() const {
        Iterators();
        std::printf(" v%u/%u",(v[2]-v[1])/4,(v[3]-v[1])/4);
        for (U p=v[1];p<v[2];p+=4) std::printf(" %u",Word(p));
        std::printf(" q%u",queue[2]);
        U node=Word(queue[1]);
        for (U i=0;i<queue[2];++i) {
            Check(node!=queue[1]);
            std::printf(" %u",Word(node+8));
            node=Word(node);
        }
        Check(node==queue[1]);
        std::printf(" t%u",Size());
        node=At(0);
        for (U i=0;i<Size();++i) {
            Check(node!=tree[1]);
            Read(node);
            U previous=node;
            Call(0xbf5400,{0,0,P(&node)});
            Node(previous,node);
        }
        Check(node==tree[1]);
    }
    // These compiler handlers have catch flags 0. Pointer-vector growth
    // has a second scope that shares only the rethrow tail at 0xbf5049.
    static void Cleanup(U operation,std::initializer_list<U> entries) {
        using vector32::Read;
        auto info=Read(Read(operation+6)+1);
        Check(Read(info)==0x19930522 && Read(info+12)==entries.size());
        auto block=Read(info+16);
        for (auto handler:entries) {
            auto entry=Read(block+16);
            Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
            Check(Read(entry+12)==handler);
            auto tail=handler;
            if (handler!=0xbf5049) {
                Check(Byte(handler+4)==0xe8 && handler+9+Read(handler+5)==0xbbc8a0);
                tail+=12;
            }
            Check(Read(tail)==0x006a006a && Byte(tail+4)==0xe8 && tail+9+Read(tail+5)==0xf0dc2a);
            block+=20;
        }
    }
    static void Limit() {
        U words=Call(0xbf4f00),targets=Call(0xbf5470);
        Check(Call(0xbf59b0)==words && Call(0xbf59c0)==words && Call(0xbf5b40)==targets);
        std::printf("maximum %u %u\n",words,targets);
        Cleanup(0xbf4880,{0xbf48e3});
        Cleanup(0xbf4f20,{0xbf503d,0xbf5049});
        Cleanup(0xbf5210,{0xbf5290});
        Cleanup(0xbf5860,{0xbf58e7});
        Cleanup(0xbf5900,{0xbf5976});
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0xbf5100);
        Check(vector32::captured);
        std::puts(vector32::expectedMessage);
    }
};
} // namespace objectivestore
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return objectivestore::Run<objectivestore::Original>(argc,argv);
}
