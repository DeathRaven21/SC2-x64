#include "../pipeline10_fixture.h"
#include "orig32.h"

static void Test(U slot) {
    U device[0x13c/4]{0x13a79b4}, pipeline[10]{};
    device[0xc8/4]=P(pipeline);
    Check(Call(0xbb7700,{0,P(&driver)},{P(pipeline)})==P(pipeline));
    Call(0xbb7880,{0,0,0,0,P(pipeline)});
    Regs self{0,P(device)};
    Call(0xbafd80,self,{0,1,0,0,0});
    Call(0xbafd70,self,{1,0});
    Call(0xbafd50,self,{1,0,0,0,0});
    Call(0xbafd60,self,{1});
    Call(0xbb2140,self,{slot});
    Call(0xbb2170,self);
    Call(0xbb2470,self);
    Call(0xbb24b0,self);
    Call(0xbb2130,self);
    Check(Call(0xbb7780,{0,P(pipeline)},{0})==P(pipeline));
}
#include "../pipeline10_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 512);
}
