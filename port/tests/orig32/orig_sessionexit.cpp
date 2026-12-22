#include "client32.h"
#include "../sessionexit_fixture.h"

namespace sessionexit {
using clients::Byte;
using clients::W;
using Handler=void(*)(int);
constexpr U base=0x18f2060;
static void __thiscall Disconnect(void* manager) { Check(P(manager)==0x100); Disconnected(); }
static void __stdcall Close(U mode) { Closed(mode==1); }
static void __cdecl Clear() { Reset();W(base+0x28)=0; }
struct Original {
    Original() {
        clients::Init();
        HookJump(0xad6d80,reinterpret_cast<void*>(Disconnect));
        HookJump(0xaea910,reinterpret_cast<void*>(Close));
        HookJump(0xaea9c0,reinterpret_cast<void*>(Clear));
    }
    void Begin(int state,bool pending,bool connected) {
        W(0x18ca630)=state;
        Byte(0x18ca5e6)=pending;
        W(base+0x28)=connected?0x100:0;
    }
    static void Nested() {
        std::printf("(%u)",Done());
        Unsubscribe(First);
        Request(-17,false);
    }
    void Subscribe(Handler handler) { Call(0xaf03d0,{},{U(handler)}); }
    static void Unsubscribe(Handler handler) { Call(0xaf0410,{},{U(handler)}); }
    using GameFn=void(*)(const GSMGameData&);
    void SubscribeGame(GameFn fn) { Call(0xaf0580,{},{U(fn)}); }
    void UnsubscribeGame(GameFn fn) { Call(0xaf05c0,{},{U(fn)}); }
    GameFn GameCallback() const {
        Check(!W(base+0x64) && !W(base+0x74));
        return reinterpret_cast<GameFn>(W(base+0x38));
    }
    bool alternate=false;
    U Default() { return Call((alternate=!alternate)?0xaf0070:0xa84000)&0xffff; }
    static U Request(int reason,bool immediate) {
        return Call(0xaf0080,{0,base},{U(reason),immediate})&0xffff;
    }
    bool Pending() const { return Byte(base+0xa5); }
    static U Done() { return Call(0xaf0250)&0xffff; }
    void Apply() { Call(0xaf0120,{0,base}); }
    void Show() {
        Check(!W(base+0x64) && !W(base+0x74));
        std::printf(" %d,%d,%d,%u",int(W(0x18ca630)),Byte(0x18ca5e6),Pending(),Done());
    }
};
} // namespace sessionexit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return sessionexit::Run<sessionexit::Original>(argc,argv);
}
