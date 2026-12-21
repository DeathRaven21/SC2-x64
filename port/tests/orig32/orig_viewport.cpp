#include "bvser.h"
#include "../indicators_fixture.h"

namespace indicators {
using bvser32::Word;
static U world[0x710/4],worldTable[12],cameraTable[32],cameras[2][0x1100/4],maps[2][8],heights[2][3];
static U frames[2],batch;
static Case data;
static bool active;

static unsigned char& Byte(U addr) { return *reinterpret_cast<unsigned char*>(addr); }
static int Cam(U c) {
    if (c!=P(cameras[0]) && c!=P(cameras[1])) std::abort();
    return c==P(cameras[1]);
}
static int Frame(U f) {
    if (f!=P(frames) && f!=P(frames+1)) std::abort();
    return f==P(frames+1);
}
static void Swap() {
    if (data.Flag(10)) world[1]=P(cameras[!Cam(world[1])]);
    if (data.Flag(11)) world[0x678/4]=P(frames+!Frame(world[0x678/4]));
}
static void Batch(U b) { if (b!=P(&batch)) std::abort(); }
static U __thiscall Projection(U c) {
    if (active) { Show('v',Cam(c)); Swap(); }
    return c+4;
}
static bool __thiscall QueryLabels(U self) {
    const bool value=Call(0xc1d230,{0,self})&255;
    Show('q',-1,-1,value);
    Byte(self+0x18)=!value;
    Swap();
    return value;
}
static void __thiscall Orders(U self,U b,U context,U t,U d) {
    if (self!=P(world) || context!=data.Context()) std::abort();
    Batch(b); Show('o',-1,-1,t,d);
}
extern "C" void VPResources(U b,U f,U v) { Batch(b); Show('r',Cam(v-4),Frame(f)); }
static void Icons(U f,U c,U b,U t) { Batch(b); Show('i',Cam(c),Frame(f),t); Swap(); }
static void Bars(U f,U c,U b,U t,U labels) { Batch(b); Show('b',Cam(c),Frame(f),t,labels); }
extern "C" void VPProjectiles(U c,U f,U b,U t,U d) { Batch(b); Show('p',Cam(c),Frame(f),t,d); Swap(); }
static void Arcs(U f,U v,U b,U t) { Batch(b); Show('a',Cam(v-4),Frame(f),t); }
extern "C" void VPEconomy(U c,U b,U t) { Batch(b); Show('e',Cam(c),-1,t); }
static void Selection(U c,U b,U t) { Batch(b); Show('s',Cam(c),-1,t); Swap(); }
extern "C" void VPCull(U c,U b) { Batch(b); Show('c',Cam(c)); Swap(); }
extern "C" void VPSphere(U c,U b) { Batch(b); Show('h',Cam(c)); }
extern "C" void VPRender(U c,U b) { Batch(b); Show('w',Cam(c)); Swap(); }
extern "C" void VPSession(U c,U f,U b) { Batch(b); Show('d',Cam(c),Frame(f)); }

// These internal leaf calls pass the camera in ECX and leave stack cleanup
// to the viewport. The resource pass has both the batch and session in registers.
__attribute__((naked)) static void Resources() {
    asm volatile("pushl 4(%esp); pushl %edx; pushl %ecx; calll _VPResources; addl $12,%esp; retl");
}
__attribute__((naked)) static void Projectiles() {
    asm volatile("pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl 16(%esp);"
                 "pushl %ecx; calll _VPProjectiles; addl $20,%esp; retl");
}
__attribute__((naked)) static void Economy() {
    asm volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; calll _VPEconomy; addl $12,%esp; retl");
}
__attribute__((naked)) static void Cull() {
    asm volatile("pushl 4(%esp); pushl %ecx; calll _VPCull; addl $8,%esp; retl");
}
__attribute__((naked)) static void Sphere() {
    asm volatile("pushl 4(%esp); pushl %ecx; calll _VPSphere; addl $8,%esp; retl");
}
__attribute__((naked)) static void Render() {
    asm volatile("pushl 4(%esp); pushl %ecx; calll _VPRender; addl $8,%esp; retl");
}
__attribute__((naked)) static void Session() {
    asm volatile("pushl 8(%esp); pushl 8(%esp); pushl %ecx; calll _VPSession; addl $12,%esp; retl");
}
static void Install() {
    world[0]=P(worldTable);
    worldTable[2]=P(reinterpret_cast<void*>(Orders));
    worldTable[11]=P(reinterpret_cast<void*>(QueryLabels));
    cameraTable[2]=P(reinterpret_cast<void*>(Projection));
    for (int slot=19;slot<=22;++slot) cameraTable[slot]=Word(0x1393e24+slot*4);
    HookJump(0xa66b10,reinterpret_cast<void*>(Resources));
    HookJump(0xa5ed90,reinterpret_cast<void*>(Icons));
    HookJump(0xa5fbe0,reinterpret_cast<void*>(Bars));
    HookJump(0xa66200,reinterpret_cast<void*>(Projectiles));
    HookJump(0xa642c0,reinterpret_cast<void*>(Arcs));
    HookJump(0xa5ac80,reinterpret_cast<void*>(Economy));
    HookJump(0xa086c0,reinterpret_cast<void*>(Selection));
    HookJump(0xa08910,reinterpret_cast<void*>(Cull));
    HookJump(0xa08b00,reinterpret_cast<void*>(Sphere));
    HookJump(0xa08d70,reinterpret_cast<void*>(Render));
    HookJump(0xa09020,reinterpret_cast<void*>(Session));
}
static void Check(Case test) {
    data=test;
    U flags[]={0x18ca5b6,0x18ca5b7,0x18ca5c8,0x18ca5c9,0x18ca5ca,0x18cad41,0x151de0d,
               P(world)+0x18,P(world)+0x19,P(world)+0x6fe};
    for (U i=0;i<10;++i) Byte(flags[i])=test.Flag(i);
    Word(0x18ca63c)=0;
    Word(0x15269d4)=Bits(test.Limit());
    U self=P(world);
    for (U k=0;k<2;++k) {
        auto c=world[1]=P(cameras[k]);
        Word(c)=P(cameraTable);
        Word(c+0x5e4)=P(maps[k]);
        maps[k][0]=P(heights[k]);
        heights[k][1]=heights[k][2]=(256u<<k)+1;
        Word(c+0xb50)=Bits(test.Aspect(k));
        Word(c+0xb70)=Bits(test.Distance(k));
        Word(c+0xb90)=Bits(float(test.Distance(k)/std::tan(0.5)*0.5));
        Query(Call(0xc20310,{0,self})==c && Call(0xc20300,{0,self})==c+4 &&
              Call(0xc20320,{0,self})==c+0xb94,float(CallF(0xc20330,{0,self})),
              float(CallF(0xc20340,{0,self})),float(CallF(0xc20350,{0,self})),
              Call(0xc1d230,{0,self})&255);
    }
    world[1]=P(cameras[test.Flag(1)]);
    world[0x678/4]=P(frames+test.Flag(2));
    active=true;
    Call(0xc205a0,{0,self},{P(&batch),test.Context(),Bits(test.Fraction()),Bits(test.Elapsed())});
    active=false;
}
} // namespace indicators

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    indicators::Install();
    return indicators::Run(argc,argv,indicators::Check);
}
