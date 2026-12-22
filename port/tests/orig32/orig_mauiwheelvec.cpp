#include "vector_length.h"
#include "vector_unwind.h"
#include "../mauiwheelvec_fixture.h"

namespace wheelvec {
template<bool vertex>
struct Original {
    static constexpr U width=vertex?32:28;
    U v[4]{};
    U Size() const { return (v[2]-v[1])/width; }
    U Capacity() const { return (v[3]-v[1])/width; }
    void* At(U pos) { return reinterpret_cast<void*>(v[1]+pos*width); }
    void Insert(U pos,const void* source,bool append) {
        if constexpr (vertex) {
            if (append) Call(0x9b3020,{0,P(source),0,0,0,P(v)});
            else Call(0x9b3780,{0,P(source)},{P(v),P(At(pos))});
        } else if (append) Call(0x9b2f40,{P(v)},{P(source)});
        else {
            U out=0;
            Check(Call(0x9b3130,{0,0,0,0,0,P(v)},{P(&out),P(At(pos)),P(source)})==P(&out));
            Check(out==P(At(pos)));
        }
    }
    ~Original() {
        Call(vertex?0x9b2ff0:0x9b2ee0,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    static void Limits() {
        if constexpr (vertex) vector32::Cleanup(0x9b3780,{0x9b38dc,0x9b38e8});
        else vector32::Cleanup(0x9b3400,{0x9b35b6,0x9b35c2});
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(vertex?0x9b3990:0x9b3690);
        Check(vector32::captured);
    }
};
} // namespace wheelvec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return wheelvec::Cases<wheelvec::Original>(argc,argv);
}
