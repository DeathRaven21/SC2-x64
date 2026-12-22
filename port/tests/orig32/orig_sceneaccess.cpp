#include "orig32.h"
#include "../sceneaccess_fixture.h"

namespace sceneaccess {
// Only the two consecutive shared reference assignments in ApplyAt. The
// surrounding simulation frame and UI callbacks do not run in this fixture.
static void __cdecl EndRequests() {}
__attribute__((naked)) static void __cdecl Requests(U,U) {
    __asm__ volatile("pushl %ebp;pushl %ebx;pushl %esi;pushl %edi;"
                     "movl 20(%esp),%ebp;movl 24(%esp),%eax;xorl %ebx,%ebx;"
                     "subl $0x254,%esp;movl %eax,0x250(%esp);"
                     "movl $0xa8b089,%edx;call *%edx;addl $0x254,%esp;"
                     "popl %edi;popl %esi;popl %ebx;popl %ebp;ret");
}
struct Original {
    struct Count { U vt,strong,weak; };
    struct Ref { U object;Count* count; };
    Count refs[4]{};
    U user[0x550/4]{};
    Original() {
        HookJump(0xa8b15f,reinterpret_cast<void*>(EndRequests));
        for (U i=1;i<4;++i) refs[i]={0,1,1};
        Check(Call(0x9fded0,{P(user)})==P(user)+0x534);
    }
    void Terrain(U w,U h,bool enabled,float level) {
        U heights[]{0,w+1,h+1};
        U terrain[0x153c/4]{};
        terrain[0]=P(heights);
        terrain[0x1534/4]=enabled;
        terrain[0x1538/4]=floats::Bits(level);
        U world[]{0,P(terrain)};
        float size[2]{};
        Check(Call(0x9fe4d0,{P(size),P(world)})==P(size));
        Print(size);
        Print(CallSSE(0x9fe520,{P(world)}));
    }
    void Publish(U a,U b) {
        U frame[0x248/4]{};
        auto assign=[&](U slot,U index) {
            if (!index) return;
            frame[slot]=index;
            frame[slot+1]=P(refs+index);
            ++refs[index].strong;
        };
        assign(0x238/4,a);assign(0x240/4,b);
        Requests(P(user),P(frame));
        if (a) --refs[a].strong;
        if (b) --refs[b].strong;
        Ref one{},two{};
        Call(0x9fde70,{P(&one),P(user)});
        Call(0x9fdea0,{P(&two),P(user)});
        Check(one.object==a && two.object==b);
        Print(one.count?one.count->strong:0u);
        Print(two.count?two.count->strong:0u);
        Call(0x870ee0,{P(&one)});
        Call(0x870ee0,{P(&two)});
        for (auto& ref:refs) Print(ref.strong);
    }
};
} // namespace sceneaccess
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return sceneaccess::Run<sceneaccess::Original>(argc,argv);
}