#pragma once
#include "maui_text.h"
#include "../mauiframe_fixture.h"

namespace mauitest {
inline U userVM;
static U __cdecl UserState() { return userVM; }
static HWND WINAPI Capture(HWND hwnd) {
    Check(U(hwnd)==4321);
    std::puts("capture");
    return nullptr;
}
static BOOL WINAPI ReleaseCaptureHost() {
    std::puts("release");
    return TRUE;
}
inline void PrepareFrame() {
    PrepareText();
    HookJump(0xac1100,reinterpret_cast<void*>(UserState));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    SetImport(0x10c5894,reinterpret_cast<void*>(Capture));
    SetImport(0x10c5898,reinterpret_cast<void*>(ReleaseCaptureHost));
    Call(0x1086570);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x15692a0);
    Check(type==0x18eb660 && Word(type+8)==0x14c);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x999720)),"CMauiFrame"));
    U local[20]{};
    Check(Call(0x999730,{0,P(local)},{0})==P(local) && local[0]==0x131f4a4);
    local[0]=0;
    Call(0x999790,{0,0,0,0,P(local)});
    Check(local[0]==0x131f4a4);
    Check(Word(0x144b878)==0x19930522 && Word(0x144b884)==1);
    U block=Word(0x144b888),entry=Word(block+16);
    Check(Word(block+12)==1 && Word(entry)==0x40 && Word(entry+12)==0x99a75e);
    U holder[4]{};
    Call(0x99a800,{P(holder)},{0});
    Check(holder[0]==0x138f610 && holder[1]==1 && holder[2]==1 && !holder[3]);
    Call(0x99a820,{0,P(holder)});
    Call(0x99a870,{P(holder)});
    Check(holder[0]==0x133fcbc);
    Check(Call(0x9b6b60,{0,P(local)},{0})==P(local) && local[0]==0x1392958);
    local[0]=0;
    Call(0x9b7000,{P(local)});
    Check(local[0]==0x1392958);
    Call(0x1086610);
    Call(0x1086590);
    Call(0x10865b0);
    for (U f=0x10865d0;f<=0x1086600;f+=16) Call(f);
    Call(0x1086650);
    Call(0x1086630);
    Check(Word(0x18eb65c)==0xff800000u);
}
inline void FinishFrame() {
    Check(Call(0x99a6d0)==0x1577e4c);
    Call(0x10b9660);
    FinishText();
}
struct FrameRoot : State {
    U joystick[0x94/4]{},frame[2]{},input=0;
    U RootPtr() const { return frame[0]; }
    FrameRoot() {
        Word(0x18ebfe4)=P(joystick);
        userVM=P(vm.wrapper);
        Call(0x10869a0);
        Call(0x10869d0);
        Bind();
    }
    void Create(U* out) {
        const int top=vm.Top();
        Check(Call(0x9997e0,{0,userVM},{P(out)})==P(out));
        Check(vm.Top()==top);
    }
    void Open(U i) {
        if (i%8==0) {
            Run("fail=true");
            Create(frame);
            Check(!frame[0] && !frame[1]);
            Run("fail=false");
        }
        Create(frame);
        if (i%8==2) {
            U old[]{frame[0],frame[1]};
            Create(frame);
            Call(0x983dc0,{0,old[0]});
            Call(0x9999f0,{P(old)});
        }
        U f=RootPtr();
        Check(f && Word(f)==0x138f544 && Word(f+0x100)==f);
        Check(Word(f+0x130)==f && Word(f+0x134)==frame[1]);
        Check(Word(frame[1]+4)==1 && Word(frame[1]+8)==2);
        input=Word(f+0x140);
        Check(input && Word(input+0x30)==f);
        Check(joystick[0x44/4]==Word(f+0x144) && joystick[0x34/4]==input+0x28);
        U ref[2]{};
        Check(Call(0x999660,{0,f},{P(ref)})==P(ref));
        Check(ref[0]==f && ref[1]==0x18eb660);
        Check(CallSSE(0x999e00,{0,0,0,0,0,f})==0xff800000u);
        Check(Call(0x999680,{f})==0);
        Call(0x999690,{f,i});
        Check(Call(0x999680,{f})==i);
        Call(0x999690,{f,0});
        Call(0x999cc0,{f},{i+300,i+500});
        if (i%8==0) {
            U window[0x10c/4]{};
            window[0x108/4]=4321;
            Word(input+0x2c)=P(window);
            Check(!Call(0x9b70c0) && !Call(0x9b70d0));
            for (U enable:{0u,1u,1u,0u,0u}) {
                Call(0x9b7070,{},{input,enable});
                Check(Byte(0x18ca545)==enable);
            }
            Word(input+0x2c)=0;
        }
        U weak[2]{1,1},copy[2]{1,1};
        Call(0x99a4d0,{P(weak)});
        Call(0x99a530,{P(copy)});
        Check(!weak[0] && !weak[1] && !copy[0] && !copy[1]);
        Call(0x99a780,{f,P(frame+1),0,0,P(weak)});
        Call(0x99a7c0,{f,P(frame+1),0,0,P(weak)});
        Check(weak[0]==f && weak[1]==frame[1] && Word(frame[1]+8)==3);
        Check(Call(0x99a6b0,{0,0,0,0,0,P(copy)},{P(weak)})==P(copy));
        Check(copy[0]==f && copy[1]==frame[1] && Word(frame[1]+4)==2);
        Call(0x9999f0,{P(copy)});
        Call(0x99a590,{P(copy),P(frame)});
        Check(Word(frame[1]+4)==2);
        Call(0x9999f0,{P(copy)});
        Call(0x99a5b0,{P(copy)});
        Check(!copy[0] && !copy[1] && Word(frame[1]+4)==1);
        Check(Call(0x99a840,{0,frame[1]},{0})==0);
        Call(i%2?0x99a570:0x99a4e0,{P(weak)});
        Check(Word(frame[1]+8)==2);
    }
    void Update(float seconds) {
        Call(0x999d20,{0,RootPtr()},{Bits(seconds)});
        Check(Word(frame[1]+4)==1 && Word(RootPtr()+0x138)==RootPtr()+0x138);
    }
    void End() {
        Call(0x983dc0,{0,RootPtr()});
        Call(0x9999f0,{P(frame)});
        Check(!joystick[0x44/4] && !joystick[0x34/4]);
        frame[0]=frame[1]=input=0;
    }
    ~FrameRoot() {
        Call(0x10b9800);
        Call(0x10b97e0);
        Word(0x18ebfe4)=0;
        userVM=0;
    }
};
} // namespace mauitest
