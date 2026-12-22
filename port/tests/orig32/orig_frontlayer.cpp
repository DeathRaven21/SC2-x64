#include "frontend_scene.h"
#include "../frontlayer_fixture.h"

namespace frontlayer {
using frontend32::Word;
using frontend32::Byte;
constexpr U self=0x18f6020;
static U cleanup;
static scenemovie::Sample* sample;
static U __cdecl Exit(U fn) { Check(fn==0x10c07c0);cleanup=fn;return 0; }
static void __thiscall PausePlayer(U,U flag) { sample->Pause(flag!=0); }
struct Original {
    frontend32::Control control;
    frontend32::Scene scene,rings;
    frontend32::Control group,child;
    U children[1]{};
    scenemovie::Sample data;
    U table[5]{},player=P(table);
    U index;
    explicit Original(U i):data(i),index(i) {
        std::memset(reinterpret_cast<void*>(self),0,0xc4);
        Call(0x1093090);
        Check(cleanup==0x10c07c0 && Word(self)==0x13b184c && Byte(self+4)==1 &&
              !Word(self+0x28) && !Word(self+0x3c) && !Word(self+0x44) &&
              !Word(self+0x6c) && !Word(self+0x50) && Word(self+0x54)==1 &&
              Byte(self+0x78) && !Byte(self+0x79) && !Byte(self+0x7a));
        Check(!Word(self+0x7c) && !Word(self+0x94) && !Word(self+0x98) &&
              !Word(self+0xb0) && !Word(self+0xb8) && !Word(self+0xbc) && !Word(self+0xc0));
        rings.Reset(true,true);
        if (i&64) Word(self+0xbc)=rings.Address();
        group.Init(i&128?"g_rings":"other");
        group.Flag(0x78)=bool(i&256);
        child.Flag(0x78)=!group.Flag(0x78);
        children[0]=child.Address();
        Word(group.Address()+0x28)=P(children);
        Word(group.Address()+0x2c)=P(children+1);
        rings.Add(group);
        scene.Reset(true,true);
        Word(self+0xb8)=scene.Address();
        control.Init(i&2?"movie":"other");
        if (i&4) scene.Add(control);
        if (i&8) {
            sample=&data;
            table[4]=P(reinterpret_cast<void*>(PausePlayer));
            Word(control.Address()+0x84)=P(&player);
            scenemovie::Sample::Created();
        }
        if (i&32) {
            auto* name="long dynamically allocated layer name";
            Call(0x405770,{0,self+0x58},{P(name),U(std::strlen(name))});
        }
        U layer[31]{};
        Check(Call(0xb1c3d0,{0,0,0,0,P(layer)})==P(layer));
        Check(layer[0]==0x13a523c && layer[21]==1);
        Check(Call(bvser32::Slot(P(layer),0),{0,P(layer)},{0})==P(layer));
        Check(!layer[14]);
    }
    ~Original() {
        if (index&8) scenemovie::Sample::Released();
        if (index&64) Check(Call(bvser32::Slot(self,0),{0,self},{0})==self);
        else Call(cleanup);
        Check(!Word(self+0x38) && !Word(self+0x6c) && !Word(self+0x28));
        cleanup=0;
        sample=nullptr;
    }
    bool Active() const { return Call(0xc49e50)&255; }
    void SetActive(bool value) { Call(0xc4adf0,{value}); }
    void NoAction(U i) {
        U event[12]{i%22};
        Check(!(Call(bvser32::Slot(self,5),{0,self},{P(event)})&255));
        Call(0xc4ade0);
        Call(0xc4a8f0,{},{P(event)});
    }
    void ShowRings(bool value) {
        Call(0xc4c180,{},{value});
        std::printf(" %d%d",group.Flag(0x78),child.Flag(0x78));
    }
    void Pause(bool value) { Call(value?0xc4ae10:0xc4ae40); }
};
} // namespace frontlayer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefdfec,reinterpret_cast<void*>(frontlayer::Exit));
    return frontlayer::Run<frontlayer::Original>(argc,argv);
}
