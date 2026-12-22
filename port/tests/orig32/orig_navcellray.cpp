#include "navigation_agent.h"
#include "../navcellray_fixture.h"

namespace navcellray {
// The fourth coordinate enters the grid walker through xmm7.
__attribute__((naked)) static void StartRay() {
    __asm__ volatile("movaps %xmm0,%xmm7;mov $0xb5a4f0,%edx;jmp *%edx");
}
struct Original {
    static U Direction(const Trial& d,float* v) {
        Call(0xb5a450,{0,P(v)},{Pack(d.a),Pack(d.b)});
        return Call(0xb5a0e0,{},{Pack(d.a),Pack(d.b)})&255;
    }
    static U Turn(const Trial& d) { return Call(0xb5a150,{d.source},{d.goal})&255; }
    static void Init(const Trial& d,Ray& r) {
        Call(P(reinterpret_cast<void*>(StartRay)),{0,P(&r),0,0,0,0,
            Bits(d.Z),Bits(d.x),0,0,Bits(d.width),Bits(d.z)},{Bits(d.X)});
    }
};
} // namespace navcellray
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    Call(0x108f760);
    return navcellray::Cases<navcellray::Original>(argc,argv);
}
