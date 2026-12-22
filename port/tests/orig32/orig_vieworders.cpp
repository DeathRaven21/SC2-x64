#include "bvser.h"
#include "vector_unwind.h"
#include "../vieworders_fixture.h"

namespace orders {
using bvser32::Word;
static U view[0x780/4],player[0x500/4],cameraTable[3],camera=P(cameraTable),projection,batch;
static U* owner=view+0x67c/4;
static U* lookup=player+0x420/4;
static U pin[2],controller[0x58/4],empty[2];
static unsigned created=0,live=0;
static State state;

static unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
static unsigned Count() { return lookup[1]?Word(lookup[1]+4):0; }
static bool Shift(U key) {
    if (key!=0x132) std::abort();
    std::putchar('k');
    return state.shift;
}
static U __thiscall Projection(U c) {
    if (c!=P(&camera)) std::abort();
    std::putchar('v');
    return P(&projection);
}
static U __thiscall NewGraph(U session,U object) {
    if (live || session!=P(player)) std::abort();
    live=++created;
    Word(object)=live;
    std::printf("+%u",live);
    return object;
}
static void __stdcall Dispose(U graph) {
    if (!live || Word(graph)!=live) std::abort();
    std::printf("-%u",live);
    live=0;
}
static void __stdcall Prepare(U cursor,U c) {
    if (cursor!=P(view)+0x684 || c!=P(&camera)) std::abort();
    std::putchar('p');
}
static void __stdcall DrawGraph(U graph,U v,U b,U context,U fraction) {
    if (graph!=owner[0] || v!=P(&projection) || b!=P(&batch) || context!=state.context ||
        fraction!=Bits(state.fraction)) std::abort();
    if (state.release) Call(0xc2b0d0,{},{P(owner)});
    std::printf("g%u:%u",live,Count());
}
static void Builds(U f,U v,U b) {
    if (f!=P(player) || v!=P(&projection) || b!=P(&batch)) std::abort();
    std::putchar('b');
}
static void __fastcall Cursor(U c,U cursor,U b) {
    if (c!=P(&camera) || cursor!=P(view)+0x684 || b!=P(&batch)) std::abort();
    std::putchar('c');
}

struct Test {
    Test() {
        cameraTable[2]=P(reinterpret_cast<void*>(Projection));
        view[1]=P(&camera);
        view[0x678/4]=P(player);
        // Keep the original session weak lookup, control block allocation,
        // copy, lock, shared disposal and weak expiration logic intact.
        HookJump(0xa23db0,reinterpret_cast<void*>(NewGraph));
        HookJump(0xa24120,reinterpret_cast<void*>(Dispose));
        HookJump(0x9a5820,reinterpret_cast<void*>(Shift));
        HookJump(0xa515f0,reinterpret_cast<void*>(Prepare));
        HookJump(0xa28ea0,reinterpret_cast<void*>(DrawGraph));
        HookJump(0xa5e030,reinterpret_cast<void*>(Builds));
        HookJump(0xa53450,reinterpret_cast<void*>(Cursor));
        vector32::Cleanup(0xa93a40,{0xa93aae});
        U sample=NewGraph(P(player),Call(0xefe00e,{},{sizeof(U)}));
        Call(0xa93eb0,{0,0,0,0,sample});
        Call(0xa93eb0,{});
        if (live) std::abort();
    }
    void Begin() {
        if (live || owner[0] || pin[0] || Count()) std::abort();
        created=0;
    }
    void Pin() { Call(0xa8c070,{},{P(player),P(pin),1}); }
    void Unpin() { Call(0xc2b0d0,{},{P(pin)}); }
    void End() {
        Call(0xc2b0d0,{},{P(owner)});
        Call(0xa92d20,{P(empty),0,0,0,P(lookup)});
        if (live) std::abort();
    }
    void Draw(const State& t) {
        state=t;
        Byte(P(view)+0x18)=t.secondary;
        Byte(P(view)+0x708)=t.update;
        Byte(P(view)+0x713)=t.force;
        Byte(P(view)+0x75d)=t.suppressed;
        Byte(P(player)+0x480)=t.paused;
        Byte(P(player)+0x488)=t.pending;
        Byte(P(player)+0x489)=t.pendingPause;
        Byte(P(player)+0x490)=t.localPause;
        Byte(P(player)+0x4bc)=t.local;
        Byte(P(player)+0x4c8)=t.focus;
        Byte(0x18ca540)=t.joystick;
        Word(0x18f252c)=t.mode<0?0:P(controller);
        controller[0x54/4]=U(t.mode);
        Call(0xc203d0,{0,P(view)});
        Call(0xc203f0,{0,P(view)},{P(&batch),t.context,Bits(t.fraction),Bits(t.elapsed)});
        if (owner[1] && Call(0xa93e70,{0,owner[1]},{0})) std::abort();
        std::printf("[%u,%u]",owner[0]?Word(owner[0]):0u,Count());
    }
};
} // namespace orders

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    orders::Test test;
    return orders::Run(argc,argv,test);
}
