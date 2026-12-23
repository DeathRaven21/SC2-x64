#include "blueprint.h"
#include "menu_vector_cleanup.h"
#include "session_storage.h"
#include "../hoverexperience_fixture.h"

namespace hoverexperience {
using bvser32::Word;

static void Limits() {
    // Exercise the legal edge and verify the original exceptional exits
    // through their MSVC catch maps without crossing into this runner's CRT.
    U raw[3]{0,0,0x3ffffffbu};
    Call(0xc1cc40,{0,4,P(raw)});
    Call(0xc1cc40,{0,0,P(raw)});
    Check(raw[2]==0x3fffffffu && !std::strcmp(reinterpret_cast<const char*>(0x13459a4),"list<T> too long"));
    storage32::Calls(0xc1ccac,0xf0dc2a);
    menu32::Cleanup(0xc1c940,{0xc1c9a3});
    menu32::Cleanup(0xc1cba0,{0xc1cc20});
    menu32::Cleanup(0xc1cec0,{0xc1cf2a});
    storage32::Calls(0xc1c9a7,0xbbc8a0);
    storage32::Calls(0xc1cc24,0xbbc8a0);
    storage32::Calls(0xc1cf3f,0xc1cd70);
}

struct OriginalList {
    U raw[3]{};
    OriginalList() {
        Check(Call(0xc1c3a0,{0,P(raw)})==P(raw));
        Check(Head() && !Size() && Word(Head())==Head() && Word(Head()+4)==Head());
    }
    ~OriginalList() {
        Call(0xc1c3c0,{0,P(raw)});
        Check(!Head() && !Size());
    }
    U Head() const { return raw[1]; }
    U Size() const { return raw[2]; }
    U At(U index) const {
        Check(index<=Size());
        auto p=Word(Head());
        while (index--) p=Word(p);
        return p;
    }
    void Insert(U pos,int value) { Call(0xc1c790,{0,P(&value)},{P(raw),At(pos)}); }
    void Sort() { Call(0xc1c440,{},{P(raw)}); }
    void Swap(OriginalList& other) { Call(0xc1c7d0,{P(raw),0,P(other.raw)}); }
    void Merge(OriginalList& other) { Call(0xc1c840,{},{P(raw),P(other.raw)}); }
    void Splice(U pos,OriginalList& source,U first,U count) {
        Call(0xc1c8e0,{0,0,P(raw),0,P(source.raw),count},
            {At(pos),source.At(first),source.At(first+count)});
    }
    void Copy(U pos,OriginalList& source,U first,U count) {
        Call(0xc1cec0,{},{P(raw),At(pos),source.At(first),source.At(first+count),0});
    }
    void Erase(U pos) {
        U out=0;
        auto p=At(pos);
        U next=Word(p);
        Check(Call(0xc1cd70,{0,0,0,0,P(raw),P(&out)},{p})==P(&out) && out==next);
    }
    void Clear() { Call(0xc1caa0,{0,0,0,0,P(raw)}); }
    void Print(Identity& ids) {
        auto prev=Head();
        auto p=Word(prev);
        for (U i=0;i<Size();++i) {
            Check(p!=Head() && Word(p+4)==prev);
            ids.Item(p,int(Word(p+8)));
            prev=p;
            p=Word(p);
        }
        Check(p==Head() && Word(p+4)==prev);
    }
};

struct Original {
    script32::State vm;
    Original() {
        blueprint32::Run(vm,script);
        blueprint32::Get(P(vm.wrapper),reinterpret_cast<U*>(0x18f50a8),"module");
    }
    ~Original() { blueprint32::Release(reinterpret_cast<U*>(0x18f50a8)); }
    std::array<U,3> Read(const char* key,U points) {
        U rank=0,low=0,high=0;
        Call(0xc1c000,{0,P(key)},{points,P(&rank),P(&low),P(&high)});
        Check(!vm.Top());
        return {rank,low,high};
    }
};
} // namespace hoverexperience

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    hoverexperience::Limits();
    return hoverexperience::Run<hoverexperience::OriginalList,hoverexperience::Original>(argc,argv);
}
