#include "calendar.h"
#include "../camerashake_fixture.h"
namespace tremor {
using U=unsigned;
static U __stdcall Millis() { return 0x461211u; }
static int __cdecl Ignore(void*) { return 0; }
struct State {
    U camera[0x1100/4]{};
    float elapsed=0,sign=1;
    U Base() { return P(camera)+0xcb4; }
    U& Word(U off) {return camera[(0xcb4+off)/4];}
    void SetEnabled(bool value) { Call(0x9bb0f0,{0,P(camera)},{U(value)}); }
    void Start(const Event& event) {
        Call(0x9bb100,{0,P(camera)},{P(&event)});
        elapsed=floats::FromBits(Word(0x1c));
    }
    void Advance(float dt) {
        elapsed=std::min(floats::FromBits(Word(0x18)),elapsed+dt);
        sign=-sign;
        Word(0x1c)=floats::Bits(elapsed);
        Word(0x20)=floats::Bits(sign);
    }
    void Read(Vector3 focus) {
        Event source;
        std::memcpy(&source,&Word(0),sizeof source);
        Print(source); Print(elapsed); Print(sign);
        Print(CallSSE(0x9b98d0,{P(&focus),0,0,0,Base()}));
        Vector3 offset{};
        Call(0x9b9980,{P(&focus),0,0,0,Base(),P(&offset)});
        Print(offset);
    }
    void End() { Print(Call(0x537600)); }
};
} // namespace tremor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    calendar32::Prepare();
    calendar32::fileTime=116444736000000000ULL+1597283321ULL*10000000;
    SetImport(0x10c55a8,reinterpret_cast<void*>(tremor::Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(tremor::Ignore));
    Call(0x10630c0);
    int result=tremor::Run<tremor::State>(argc,argv);
    Call(0x1098fb0);
    return result;
}
