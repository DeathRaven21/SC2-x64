#include "vector_length.h"
#include "vector_unwind.h"
#include "../launchsources_fixture.h"

namespace launchsources {
using vector32::Read;
struct Original {
    U v[4]{};
    U Size() const { return (v[2]-v[1])/36; }
    U At(U i) const { return v[1]+36*i; }
    void Resize(U n) {
        Call(0xa74f90,{0,0,P(v)},{n});
        Check(Size()==n);
    }
    void Set(U at,U id) {
        auto name=Name(id);
        auto* item=reinterpret_cast<U*>(At(at));
        item[0]=id;
        item[8]=~id;
        Call(0x405770,{0,At(at)+4},{P(name.data()),U(name.size())});
    }
    void Insert(U at,U count,U source) {
        auto size=Size();
        Call(0xa75280,{},{P(v),At(at),count,At(source)});
        Check(Size()==size+count);
    }
    void Erase(U first,U last) {
        U next=0,old=Size();
        Check(Call(0xa75230,{0,0,0,0,0,P(v)},{P(&next),At(first),At(last)})==P(&next));
        Check(next==At(first) && Size()==old-(last-first));
    }
    void Trace() const {
        Show(Size());Show((v[3]-v[1])/36);
        for (U p=v[1];p!=v[2];p+=36) {
            auto& text=*reinterpret_cast<const stats32::Text*>(p+4);
            Source(Read(p),text.c_str(),text.size,Read(p+32));
        }
    }
    ~Original() {
        Resize(0);
        if (v[1]) Call(0xbbc8a0,{},{v[1]});
    }
    static void Limits() {
        vector32::Cleanup(0xa75280,{0xa7544b,0xa7552b});
        vector32::Cleanup(0xa759b0,{0xa759f3});
        vector32::Cleanup(0xa75b30,{0xa75b75});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(0x5e6360);
        Check(vector32::captured);
    }
};
} // namespace launchsources

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return launchsources::Cases<launchsources::Original>(argc,argv);
}
