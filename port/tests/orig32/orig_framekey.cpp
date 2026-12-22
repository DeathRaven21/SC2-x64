#include "maui_frame.h"
#include "../framekey_fixture.h"

namespace mauitest {
static bool consume;
static bool __thiscall Scene(void*,U* e) {
    SceneKey(e[0],e[2],e[3],e[6],e[7],e[8],e[14],e[9]!=0);
    return consume;
}
static void __thiscall Change(void*) { std::printf("K%u ",Call(0x9a59b0)!=0); }
struct Original : FrameRoot {
    bool Submit(KeySample sample) {
        U label=Call(0x983d70,{0,RootPtr(),RootPtr()});
        Check(label);
        U methods[13]{},target[]{P(methods)};
        methods[5]=P(reinterpret_cast<void*>(Scene));
        methods[12]=P(reinterpret_cast<void*>(Change));
        consume=sample.Consume();
        U focus=sample.Focus()?label:0,scene=sample.Scene()?P(target):0;
        Call(0x9a58d0,{},{focus,0});
        Call(0x9a5990,{scene,0,U(sample.Block())});
        Check(Call(0x9a5980)==focus && Call(0x9a59b0)==scene && Byte(0x1526a1d)==sample.Block());
        if (sample.Scene() && sample.i%5==0) Call(0x9a5990,{scene,0,U(sample.Block())});
        if (sample.Capture()) Call(0x9b6c00,{},{sample.Expired()?0:RootPtr()});
        Byte(0x18f25ac)=sample.Disabled();
        Check((Call(0x9b6bb0)&255)==sample.Disabled());
        U e[0x40/4]{};
        Byte(P(e)+0x1c)=sample.Skipped();
        e[0x28/4]=sample.Key();
        e[0x34/4]=sample.Raw();
        Byte(P(e)+0x2c)=sample.Control();
        Byte(P(e)+0x2d)=sample.Shift();
        Byte(P(e)+0x2e)=sample.Alt();
        U fn=Word(0x1529a2c+20*(sample.Type()-9));
        Check(fn==0x9b77d0 || fn==0x9b78e0 || fn==0x9b79f0);
        Call(fn,{0,input},{P(e)});
        Call(0x9b6da0);
        Call(0x9a5990,{0,0,1});
        Call(0x9a58d0,{},{0,1});
        Byte(0x18f25ac)=0;
        return Byte(P(e)+0x1c)!=0;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFrame();
    Call(0x1087430);
    int result=FrameKeyCases<Original>(argc,argv);
    Call(0x10b9d70);
    FinishFrame();
    return result;
}
