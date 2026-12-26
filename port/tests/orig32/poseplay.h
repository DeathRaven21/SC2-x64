#pragma once
#include "anipose.h"
#include "animcontrol.h"
#include "../poseplay_fixture.h"

namespace poseplay {
using anim32::Word;
static __attribute__((naked)) void SetFraction() {
    asm volatile("movaps %xmm0,%xmm6\n\tmovl $0x5ef9a0,%eax\n\tjmp *%eax");
}
struct Original {
    static void Setup() {
        scm32::Prepare();
        Call(0x106af80);
        Call(0x106af60);
        U user[6]{},interp[7]{};
        user[3]=user[4]=interp[4]=interp[5]=~0u;
        Call(0x5ef600,{P(user)});
        Call(0x5ef990,{P(interp)});
        Check(!user[3] && !user[4] && !interp[4] && !interp[5]);
    }
    static void Finish() { anim32::Finish(); }
    anim32::Mesh mesh;
    anim32::Clip clip;
    pose32::Pose a,b,out;
    U p=out.p;
    Original(const std::string& path,const std::string& model,float scale)
        : mesh(model),clip(path),a(mesh,scale),b(a),out(a) {
        U n=pose32::Count(p);
        Check(n);
        Call(0x5effb0,{0,p});
        Word(p+0x80)=0;
        Call(0x5efec0,{0,0,0,0,p});
        Check(pose32::Flags(pose32::Bone(p,0))&1);
        Word(p+0x80)=n;
    }
    void Add(U side,Source source) { Add(side,source,clip); }
    void Add(U side,Source source,const anim32::Clip& animation) {
        U c=Call(0xefe00e,{},{128});
        anim32::Init(c,animation,mesh,source.mode);
        Word(c+0x64)=U(source.id);
        Word(c+0x3c)=Bits(source.rate);
        Call(0xb319a0,{0,0,0,0,c,0,Bits(source.previous)});
        Call(0xb319a0,{0,0,0,0,c,0,Bits(source.time)});
        Word(c+0x68)=source.usePrevious;
        Call(0xb34600,{c,0,0,0,0,0,Bits(source.weight)});
        U ref[2]{c,0};
        Call(0x5f8d10,{0,P(ref+1)},{c});
        Check(Call(0x5f0380,{side ? b.p : a.p,0,0,0,0,P(ref)})&255);
        U alias[2]{};
        Check(Call(0x5ef120,{P(ref),0,0,0,P(alias)})==P(alias));
        Check(alias[0]==c && alias[1]==ref[1] && Word(alias[1]+4)==3);
        Call(0x429250,{0,alias[1]});
        Call(0x429250,{0,ref[1]});
    }
    void Merge() {
        Call(0x5ef750,{},{p,a.p,b.p});
        for (U t:{a.p,b.p})
            for (U k=Word(t+0x44);k<Word(t+0x48);k+=8) Emit(Word(Word(k)+0x68)&255);
        Check((Word(p+0x48)-Word(p+0x44))/8==(Word(p+0x68)-Word(p+0x64))/28);
        U ptr=Word(p+0x44);
        for (U k=Word(p+0x64);k<Word(p+0x68);k+=28,ptr+=8) {
            Check(Word(k+16)==Word(ptr) && Word(Word(ptr)+0x64)==Word(k+24));
            Emit(reinterpret_cast<void*>(k),4);
            Emit(Word(k+24));
        }
        Step();
    }
    float Interpolate(float fraction) {
        auto fn=P(reinterpret_cast<void*>(SetFraction));
        return floats::FromBits(CallSSE(fn,{0,0,0,0,0,0,Bits(fraction)},{p}));
    }
    void Fade(float dt) {
        for (U i=Word(p+0x44);i<Word(p+0x48);i+=8) {
            U c=Word(i);
            if (dt==.2f && Word(c+0x64)%2) Call(0xb34560,{0,0,0,0,c},{0,Bits(.25f)});
        }
        Call(0x5efde0,{0,0,0,0,p},{Bits(dt)});
    }
    void Users(const std::vector<User>& users) {
        struct Item { U clip,control; User info; };
        static_assert(sizeof(Item)==24);
        std::vector<Item> input;
        for (auto& u:users) input.push_back({clip.p,0,u});
        U v[4]{0,P(input.data()),P(input.data())+U(input.size())*24,0};
        v[3]=v[2];
        Call(0x5ef150,{0,0,0,0,p},{P(v)});
        Check((Word(p+0x78)-Word(p+0x74))/24==(Word(p+0x58)-Word(p+0x54))/8);
        U ptr=Word(p+0x54);
        for (U k=Word(p+0x74);k<Word(p+0x78);k+=24,ptr+=8) {
            Check(Word(ptr)==Word(k+12) && Word(ptr+4)==Word(k+16));
            Emit(reinterpret_cast<void*>(k),3);
            Emit(Word(k+20));
        }
    }
    bool UserTimes(U tick,float fraction) {
        U sim[0x478/4]{};
        sim[0x474/4]=tick;
        Word(0x18ca63c)=P(sim);
        bool result=Call(0x5ef610,{0,p,0,0,0,0,Bits(fraction)})&255;
        Word(0x18ca63c)=0;
        return result;
    }
    void Snapshot(bool user) {
        U v=p+(user ? 0x50 : 0x40);
        Emit((Word(v+8)-Word(v+4))/8);
        for (U i=Word(v+4);i<Word(v+8);i+=8) {
            U c=Word(i);
            Emit(reinterpret_cast<void*>(c),7);
            Emit(reinterpret_cast<void*>(c+0x2c),3);
            Emit(Word(c+0x3c));
            Emit(Word(c+0x60));
            Emit(Word(c+0x64));
            Emit(Word(c+0x68)&255);
        }
        Step();
    }
};
} // namespace poseplay
