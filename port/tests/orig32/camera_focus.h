#pragma once
#include "camera.h"
#include "height_map.h"
#include "bvser.h"
#include "../camerafocus_fixture.h"
#include <windows.h>
#include <new>

namespace camfocus {
using namespace camera32;
using bvser32::Word;
struct Driver {
    alignas(16) U raw[0x1100/4]{},session[0x600/4]{},army[0x200/4]{},owner=P(army);
    U map[0x1578/4]{0,0,12,10,228,220};
    U c=P(raw);
    Camera* secondary=new(raw+0x60/4) Camera;
    Camera* eye=new(raw+0x5e8/4) Camera;
    U units[4][0x1c0/4]{},visual[0x50/4]{},resource[0x40/4]{},lod[0x30/4]{},mesh[0x50/4]{};
    U firstLod=P(lod);
    U clockSlot=P(reinterpret_cast<void*>(Time)),clock[2]{P(&clockSlot)};
    U head[2]{P(head),P(head)};
    struct Event { char value[28];U tracking; };
    U eventSlot=P(reinterpret_cast<void*>(Change)),listener[3]{P(&eventSlot),c+4,c+4};
    static void __thiscall Change(U*,Event event) {
        std::printf("%s%d ",event.value+4,int(event.tracking&255));
    }
    static float __thiscall Time(U* self) { return floats::FromBits(self[1]); }
    static void Flag(U addr,bool value) { *reinterpret_cast<unsigned char*>(addr)=value; }
    Driver(const Trial& t,terrain32::Map& heights) {
        map[0]=P(&heights);
        map[0x1534/4]=t.n%3==1;map[0x1538/4]=Bits(1.25f);
        Word(c)=0x1393e24;
        Call(0x406990,{c+12});Flag(c+16,true);
        Word(c+4)=Word(c+8)=P(listener+1);
        std::memcpy(raw+0x5cc/4,"WorldCamera",12);
        Word(c+0x5dc)=11;Word(c+0x5e0)=15;
        Word(c+0x5e4)=P(map);
        Word(c+0xc24)=P(head);Word(c+0xc2c)=P(head);Word(c+0xc30)=~0u;
        Word(c+0xc40)=P(clock);clock[1]=Bits(t.Time());
        Word(0x18ca63c)=P(session);
        session[0x408/4]=P(&owner);
        Flag(0x18ca540,t.controller);
        Flag(c+0x10e5,t.lockFocus);Flag(c+0x10e6,t.lockFov);
        Flag(c+0xc4c,t.custom);
        Word(0x1526a0c)=Bits(t.expand);
        Word(0x15269d8)=Bits(43.f);Word(0x15269dc)=Bits(70.f);
        Point2 pos{4,6},size{800,600};
        Call(0x9b9c50,{0,c},{P(&pos),P(&size)});
        Word(c+0xb58)=Bits(1.f);
        Word(c+0xb60)=Bits(t.tilt);Word(c+0xb64)=Bits(.85f);
        Word(c+0xb68)=Bits(t.yaw);Word(c+0xb6c)=Bits(2.75f);
        Word(c+0xb70)=Bits(77.f);Word(c+0xb74)=Bits(90.f);
        // A single live first LOD and the cached unit pose at interpolation 1.
        visual[0x20/4]=P(resource);
        for (U j=0;j<3;++j) visual[0x38/4+j]=Bits(1.f);
        resource[0x30/4]=P(&firstLod);resource[0x34/4]=P(&firstLod+1);
        lod[0x24/4]=P(mesh);
        auto box=t.Model();
        std::memcpy(mesh+0x34/4,&box,sizeof box);
        for (U j=0;j<4;++j) {
            auto p=t.Unit(j);
            std::memcpy(units[j]+0x80/4,&p,sizeof p);
            std::memcpy(units[j]+0x194/4,&p,sizeof p);
            units[j][0x184/4]=units[j][0x1a0/4]=Bits(1.f);
            units[j][0x1a8/4]=100+j;
            units[j][0x2c/4]=P(visual);
        }
    }
    ~Driver() {
        Call(0x9c6140,{0,0,0,0,0,c+0xc20});
        Call(0x4069f0,{0,c+12});
        secondary->~Camera();eye->~Camera();
        Word(0x18ca63c)=0;
        Flag(0x18ca540,false);
    }
    void FocusPosition(Vector3 point,float seconds) { Call(0x9bd380,{0,c},{P(&point),Bits(seconds)}); }
    void FocusBounds(Box box,float seconds) { Call(0x9bd490,{0,c},{P(&box),Bits(seconds)}); }
    void FocusEntity(float seconds) { Call(0x9bd6e0,{0,c},{P(units[1]),Bits(seconds)}); }
    void Move(const Trial& t) {
        auto point=t.point;
        Call(0x9bdf30,{0,c},{P(&point),Bits(-t.yaw),Bits(t.tilt+.033f),Bits(t.distance),Bits(t.lens),Bits(t.seconds)});
    }
    void MoveFov(float f,float seconds) { Call(0x9be0c0,{0,c},{Bits(f),Bits(seconds)}); }
    void MoveRange(float d,float seconds) { Call(0x9be110,{0,c},{Bits(d),Bits(seconds)}); }
    void Rates(float a,float b) {
        Regs regs{c};
        regs.xmm0=Bits(a);
        U arg=Bits(b);
        call_orig(0x9ba520,&regs,&arg,1);
    }
    void Zoom(float d,float steps) {
        Regs regs{c};
        regs.xmm0=Bits(d);
        U arg=Bits(steps);
        call_orig(0x9be160,&regs,&arg,1);
    }
    void Select(U mask,float seconds,bool follow) {
        U selected[3]{};
        Call(0x9c5d40,{0,0,0,0,P(selected)});
        for (U j=0;j<4;++j) if (mask&(1u<<j)) {
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{P(selected),P(units[j])});
        }
        Call(0x9bd790,{0,c},{P(selected),follow,Bits(30.f),Bits(seconds)});
        Call(0x9c2560,{P(selected)});
    }
    void Next() { Call(0x9be180,{0,c}); }
    void Expire(U j) {
        U& first=units[j][2];
        while (first) {
            U link=first;
            first=Word(link+4);
            Word(link)=Word(link+4)=0;
        }
    }
    void Stop() { Call(0x9ba4b0,{0,c}); }
    static void Vector(U addr) { Vector3 p;std::memcpy(&p,reinterpret_cast<void*>(addr),sizeof p);Print(p); }
    void Report() {
        Print(Word(c+0xbb0));Print((Word(c+0xb54)>>8)&255);
        Print(Word(c+0xb70));Print(Word(c+0xb74));
        Vector(c+0xb94);Vector(c+0xbb4);
        for (U pos:{0xb58,0xb5c,0xb60,0xb68,0xb64,0xb6c}) Print(Word(c+pos));
        Box box;
        std::memcpy(&box,raw+0xc08/4,sizeof box);
        Print(box);
        Vector(P(session)+0x510);
        Print(Word(c+0xba8));Print(Word(c+0xbac));
        Vector(c+0xc54);
        for (U pos=0xc60;pos<=0xc78;pos+=4) Print(Word(c+pos));
        Vector(c+0xc7c);Vector(c+0xc88);
        for (U pos=0xc94;pos<=0xcb0;pos+=4) Print(Word(c+pos));
        Print(Word(c+0xb78));Print(Word(c+16)&255);
        Print(Word(c+0xc28));
        auto unit=Call(0x9bb250,{0,c});
        Print(unit ? Word(unit+0x1a8) : 0u);
    }
};
} // namespace camfocus
