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
    Original() {
        Call(0xbf4240,{0,0,0,0,P(queue)});
        Call(0xbf3f40,{},{P(tree)});
    }
    ~Original() {
        Call(0xbf4080,{P(tree)});
        Call(0xbf4260,{P(queue)});
        Call(0xbf4160,{0,0,0,0,P(v)});
        Check(!tree[1] && !tree[2] && !queue[1] && !queue[2] && !v[1] && !v[2] && !v[3]);
    }
    void Insert(U pos,U id) {
        // Pointer payloads are opaque. Their ordinal substitutes for the
        // address shared by the vector and notification queue.
        Call(0xbf42d0,{P(&id)},{P(queue)});
        Call(0xbf4f20,{},{P(v),v[1]+4*pos,P(&id)});
    }
    void Emplace(int key,U tag) {
        U node[26]{},out=0;
        auto text=Name(tag);
        node[3]=U(key);
        Call(0xbec640,{},{P(node+4)});
        Call(0x405770,{0,P(node+4)},{P(text.c_str()),U(text.size())});
        node[18]=tag;
        Byte(P(node+19))=tag%2!=0;
        // An end hint forces the general insertion path when the key
        // precedes the rightmost node or repeats a previous key.
        Call(0xbf44b0,{P(tree),0,0,0,P(&out)},{tree[1],P(node+3)});
        if (tag%2) Call(0xbf43b0,{},{P(node+3)});
        else Call(0xbf5ec0,{},{P(node)});
        Check(out && out!=tree[1]);
        Read(out);
    }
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
    void Dump() const {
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
            Call(0xbf5400,{0,0,P(&node)});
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