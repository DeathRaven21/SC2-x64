#include "poseplay.h"
#include "classic_locale.h"
#include "console.h"
#include "../poseblend_fixture.h"

namespace poseplay {
struct BlendDriver : Original {
    using Original::Original;
    struct Camera {
        U slots[40]{};
        U* vtable=slots;
        float distance=noCamera;
        static const char* __thiscall Name(void*) { return "WorldCamera"; }
        static void __thiscall Viewport(void*,float* origin,float* size) { ReadViewport(origin,size); }
        static float __thiscall Distance(U* p,const float* pos) {
            ReadCameraPosition(pos);
            return floats::FromBits(p[1]);
        }
        Camera() {
            slots[1]=P(reinterpret_cast<void*>(Name));
            slots[4]=P(reinterpret_cast<void*>(Viewport));
            slots[39]=P(reinterpret_cast<void*>(Distance));
        }
    } camera;
    U cameraRef=P(&camera.vtable);
    void Supply(float distance) {
        camera.distance=distance;
        U p=Call(0x9c12a0);
        Check(p==0x1934778);
        Word(p+4)=P(&cameraRef);
        Word(p+8)=Word(p+12)=Word(p+4)+(distance==noCamera ? 0 : 4);
    }
    static void Setup() {
        Original::Setup();
        console32::SetupCommands();
        for (U i=0;i<5;++i) {
            Call(0x106ab30+64*i);
            auto* c=console32::FindCommand(commands[i]);
            Check(c);
            if (!binary) std::printf("%s %s\n",c->name,c->help);
        }
        if (!binary) Settings();
    }
    static void Finish() {
        U cameras=Call(0x9c12a0);
        Word(cameras+4)=Word(cameras+8)=Word(cameras+12)=0;
        Call(0x10ba4a0);
        for (U i=5;i--;) {
            Call(0x10a2400+48*i);
            Check(!console32::FindCommand(commands[i]));
        }
        console32::FinishCommands();
        Original::Finish();
    }
    static void Execute(const char* c) { console32::ExecuteCommand(c); }
    static void Settings() {
        Emit(Word(0x18ca4cf)&255);
        Emit(Word(0x15276f8));
        Emit(Word(0x18ca4f3)&255);
        Emit(Word(0x18ca500)&255);
        Emit(Word(0x18ca501)&255);
        Step();
    }
    void Bone(U side,U i,U flags,const float* x) {
        U bone=pose32::Bone(side==0 ? a.p : side==1 ? b.p : p,i);
        Word(bone+0x60)=flags;
        std::memcpy(reinterpret_cast<void*>(bone+0x38),x,28);
    }
    void Poses(float start,float end) {
        Word(a.p+0x2c)=Bits(start);
        Word(b.p+0x2c)=Bits(end);
        Word(p+0x1c)=Bits(12.5f);
        Word(p+0x20)=Bits(-55.f);
        Word(p+0x24)=Bits(3.25f);
    }
    void Scaffold(Source live,const float* position) {
        anim32::Clip door(doorName);
        Add(0,live,door);
        const U pose=a.p,controls=Word(pose+0x44);
        Check(Word(pose+0x48)-controls==16);
        Emit(Word(Word(controls)+0x64));
        Emit(Word(Word(controls+8)+0x64));
        float origin[]{1.f,-0.f,-0.f,-0.f,position[0],position[1],position[2]};
        std::memcpy(reinterpret_cast<void*>(pose+12),origin,sizeof origin);
        for (U i:scaffoldBones) {
            U local=pose32::Bone(pose,i)+0x1c;
            Check(Call(0x5f06a0,{},{pose,i,pose+0x40,local})&255);
            Emit(reinterpret_cast<void*>(local),7);
            Emit(reinterpret_cast<void*>(Call(0x5effb0,{i,pose})),7);
        }
        Check(Call(0x5f03d0,{pose,0,U(live.id)})&255);
    }
    void Raw(U i) {
        U result[7]{};
        Emit(Call(0x5f06a0,{},{p,i,p+0x40,P(result)})&255);
        Emit(result,7);
    }
    void Sample(U i,float total) {
        U result[7]{};
        Emit(Call(0x5f05e0,{i,p},{Bits(total),P(result)})&255);
        Emit(result,7);
    }
    void Update() { Call(0x5f0470,{},{p}); }
    void Mix(float distance,float total,float f,int count) {
        Supply(distance);
        Call(0x5efa60,{U(count)},{p,Bits(total),Bits(f),a.p,b.p});
    }
    void Play(float distance,float f,int count,U tick) {
        U sim[0x478/4]{};
        sim[0x474/4]=tick;
        Word(0x18ca63c)=P(sim);
        Supply(distance);
        Call(0x5efd60,{0,0,0,0,p,b.p},{Bits(f),a.p,U(count)});
        Word(0x18ca63c)=0;
    }
    void Skin(int index,float scale) {
        alignas(16) U m[12];
        std::memset(m,0x54,sizeof m);
        Emit(Call(0x5effe0,{U(index),p},{Bits(scale),P(m)})&255);
        Emit(m,12);
    }
    void Output() {
        Emit(Word(p+0x2c));
        for (U i=0;i<pose32::Count(p);++i) {
            U bone=pose32::Bone(p,i);
            Emit(pose32::Flags(bone));
            Emit(reinterpret_cast<void*>(bone+0x1c),14);
            Emit(reinterpret_cast<void*>(Call(0x5effb0,{i,p})),7);
        }
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    using namespace poseplay;
    return RunBlends<BlendDriver>(argc,argv);
}
