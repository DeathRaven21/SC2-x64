#include "vector_length.h"
#include "vector_unwind.h"
#include "../simreserve_fixture.h"

namespace simreserve {
// Enter each MSVC cleanup with its stack slot populated. The isolated
// host terminates the catch at the null exception/rethrow pair.
__attribute__((naked)) static U __cdecl Cleanup(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tsubl $24,%esp\n\t"
                     "movl 12(%ebp),%edx\n\tmovl %edx,-20(%ebp)\n\t"
                     "call *8(%ebp)\n\tud2");
}
__attribute__((naked)) static void __stdcall Rethrow(U,U) {
    __asm__ volatile("movl 4(%esp),%edx\n\torl 8(%esp),%edx\n\txorl %eax,%eax\n\t"
                     "testl %edx,%edx\n\tsetz %al\n\tleave\n\tret");
}

struct Original {
    U tags[2]{1,2};
    U owners[2][3]{{0,1,1},{0,1,1}};
    U meshes[4]{},armies[4]{},other[4]{};
    void Reserve(U n) {
        Call(0x8804a0,{0,P(meshes)},{n});
        Call(0x883c90,{0,P(armies)},{n});
    }
    void Append(U k) {
        U t=k ? P(tags+k%2):0;
        Check(armies[2]+4<=armies[3] && meshes[2]+8<=meshes[3]);
        *reinterpret_cast<U*>(armies[2])=t;
        armies[2]+=4;
        auto* m=reinterpret_cast<U*>(meshes[2]);
        m[0]=k==4 ? 0:t;
        m[1]=k ? P(owners[k%2]):0;
        if (k) ++owners[k%2][1];
        meshes[2]+=8;
    }
    void Swap(bool self) {
        Call(0x887290,{0,P(armies),self ? P(armies):P(other)});
    }
    void Trace() {
        Show((meshes[3]-meshes[1])/8);
        for (U p=meshes[1];p!=meshes[2];p+=8) {
            auto t=vector32::Read(p);
            Show(t ? vector32::Read(t):0);
        }
        for (auto& owner:owners) Show(owner[1]);
        for (auto* v:{armies,other}) {
            Show((v[3]-v[1])/4);
            for (U p=v[1];p!=v[2];p+=4) {
                auto t=vector32::Read(p);
                Show(t ? vector32::Read(t):0);
            }
        }
    }
    ~Original() {
        Call(0x768350,{meshes[1]},{meshes[2],0});
        for (auto& owner:owners) Check(owner[1]==1);
        for (auto* v:{meshes,armies,other}) Call(0xbbc8a0,{},{v[1]});
    }
    static void Exceptions() {
        vector32::Cleanup(0x8804a0,{0x880585});
        vector32::Cleanup(0x883c90,{0x883d5b});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(Rethrow));
        for (U handler:{0x880585,0x883d5b})
            Check(Cleanup(handler,Call(0xefe00e,{},{64}))==1);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x764f90);
        Check(vector32::captured);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        for (U helper:{0x72b8a0,0x884030}) {
            vector32::captured=false;
            Call(helper);
            Check(vector32::captured);
        }
    }
};
} // namespace simreserve

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simreserve::Cases<simreserve::Original>(argc,argv);
}
