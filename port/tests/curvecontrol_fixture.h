#pragma once
#include "float_fixture.h"
#include <string>

namespace curvecontrol {
using U=unsigned;
using floats::Bits;
struct Definition {
    const wchar_t *name,*group,*label;
    float minimum,maximum,value,spread;
    bool alwaysWrite;
};
struct Point { int x,y; };
struct Key { float x,y,z; };
enum Input { Left=1,Middle,Right,LeftUp,MiddleUp,RightUp,Leave,Move,Wheel };
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Text(const wchar_t* s) {
    std::putchar('[');
    if (s) while (*s) std::printf("%04x",U(*s++));
    std::putchar(']');
}
inline void Show(float f) { std::printf("%08x",Bits(f)); }
inline void Show(Key k) { Show(k.x);Show(k.y);Show(k.z); }
inline void Output(const std::string& s) {
    std::putchar('<');
    for (unsigned char v:s) std::printf("%02x",v);
    std::putchar('>');
}
inline void State(U index,U mode,bool captured,int x,int y,U count) {
    std::printf(" (%u,%u,%u,%d,%d,%u)",index,mode,U(captured),x,y,count);
}
inline void Created(int id,const wchar_t* name) { std::printf(" +%d",id);Text(name); }
inline void Changed(int id) { std::printf(" E%d",id); }
inline void Event(char c) { std::putchar(c); }

template<class Driver> int Cases(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):512;
    floats::Random rng{0x743430};
    for (U i=0;i<n;++i) {
        auto definition=Driver::Describe(i%27);
        std::printf("%u ",i);
        Text(definition.name);Text(definition.group);Text(definition.label);
        Show(definition.minimum);Show(definition.maximum);
        Show(definition.value);Show(definition.spread);
        std::printf("%u",U(definition.alwaysWrite));
        float range=(i%9+1)*1.625f;
        int width=36+int(rng.Next()%420),height=18+int(rng.Next()%275);
        {
            Driver d(0x25d+i%27,range,definition);
            d.Name(definition.label,(i%11==7)?L"OtherCurve":definition.name);
            d.Size(width,height);
            d.Record();
            d.Write(i%4);
            auto mouse=[&](Input event,int x,int y,bool ctrl=false,bool alt=false,int rotation=0) {
                d.Mouse(event,x,y,ctrl,alt,rotation);
                d.Record();
            };
            int x=int(rng.Next()%width),y=int(rng.Next()%height);
            mouse(Right,x,y,true);
            mouse(Left,x,y,true,i%2);
            mouse(Left,width/2,height/4,true);
            mouse(LeftUp,x,y);
            mouse(Left,x+10,y);
            mouse(Right,x,y,false,i%2);
            mouse(Move,x*2-5,y*2-5);
            mouse(RightUp,x,y);
            mouse(Right,x,y,false,!(i%2));
            mouse(Move,x/2,y/2);
            mouse(Leave,x,y);
            mouse(Middle,x,y);
            mouse(Move,x,y-height/3);
            mouse(Move,x,y+height/2);
            mouse(MiddleUp,x,y);
            mouse(Left,x,y,false,true);
            mouse(Move,x+7,y-height/2);
            mouse(LeftUp,x,y);
            d.Replace({(int(i%5)-1)*range*.5f,rng.Value(),float(int(i%21)-10)*.0625f});
            d.Record();
            mouse(Right,width/2,height/2,true);
            mouse(Wheel,x,y,false,false,i%3==0?120:i%3==1?-120:6800);
            d.Size(width+2,height+1);
            d.Range(float(i%23+1)*.375f);
            d.Record();
            d.Write(i%4);
        }
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace curvecontrol
