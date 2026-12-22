#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../icontextures_fixture.h"

namespace icontextures {
struct Control { U vt=0,strong=1,weak=1; };
struct Texture { U value; Control* owner; };
struct Host {
    Control refs[4];
    stats32::Vector<Texture> list{};
    explicit Host(U n) {
        if (n) Check(Call(0xa626e0,{0,0,0,0,n,P(&list)})&255);
        Check(Call(0xa63340)==0x1fffffffu);
    }
    U Size() const { return list.begin ? U(list.end-list.begin):0; }
    void Erase(U a,U b) {
        U it=~0u;
        Check(Call(0xa62b00,{0,0,0,0,0,P(&list)},
                   {P(&it),P(list.begin)+a*8,P(list.begin)+b*8})==P(&it));
        Check(it==P(list.begin)+a*8);
    }
    void Insert(U at,U count,U value) {
        Texture fill{value,value?&refs[value-1]:nullptr};
        Call(0xa62b80,{},{P(&list),P(list.begin)+at*8,count,P(&fill)});
    }
    void Generic() {
        Call(0xa62320,{0,P(&list)});
        Check(Size()==8);
    }
    void Trace() {
        U cap=list.begin ? U(list.cap-list.begin):0;
        Check(Call(0xa63350,{P(&list)})==cap);
        Print(cap);Print(Size());
        for (U j=0;j<Size();++j) {
            auto& slot=list.begin[j];
            Check(Call(0xa62340,{P(&list),0,j})==P(&slot));
            Print(slot.value);
        }
        for (auto& owner:refs) { Check(owner.weak==1);Print(owner.strong); }
    }
    void Release() {
        Call(0xa62b60,{0,P(list.end)},{P(list.begin)});
        list.end=list.begin;
        Call(0xa62730,{0,0,0,0,P(&list)});
        for (auto& owner:refs) Check(owner.strong==1 && owner.weak==1);
    }
};
} // namespace icontextures

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    int rc=icontextures::Run<icontextures::Host>(argc,argv);
    vector32::Cleanup(0xa62b80,{0xa62cf6,0xa62dbb});
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0xa62e70);
    icontextures::Check(vector32::captured);
    return rc;
}
