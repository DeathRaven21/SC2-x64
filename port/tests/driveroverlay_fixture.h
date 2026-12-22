#pragma once
#include "client_fixture.h"
#include "float_fixture.h"

namespace driveroverlay {
using clients::Check;
using clients::U;
struct FontSize { float height,ascent,leading; };
static FontSize font;
static float Measure(const char* text) {
    std::printf("W%s ",text);
    float width=0;
    for (;*text;++text) width+=3.25f+float(*text&3)*.375f;
    return width;
}
template<class V>
static void Text(const char* text,const V& p,const V& u,const V& v,U color,float limit) {
    std::printf("T%s ",text);
    floats::Print(p); floats::Print(u); floats::Print(v);
    floats::Print(color); floats::Print(limit);
}
static U trial=0;
static float Ping(U i) { return float((trial*17+i*19)%13681)/16; }
template<class Driver> int Exercise(int argc,char** argv) {
    floats::Random r{0x86ccc0};
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    for (;trial<count;++trial) {
        U n=trial%11,b=clients::Base(trial);
        Driver d(n,int(trial%29)-13,true);
        for (U i=0;i<n;++i) d.Add(clients::Nickname(i),i);
        for (U i=0;i<n;++i) {
            U f=r.Next();
            d.Set(i,{b+f%7-3,r.Next(),r.Next(),b-r.Next()%8,bool(f%2),f%5==3,
                     f%7==2,int(r.Next()%29)-13});
            for (U j=0;j<n;++j) d.Ack(i,j,b+r.Next()%11-5);
        }
        d.Progress(trial%4!=1,b,b+(trial%4==0),b+(trial%4==3),b+2);
        d.Clock();
        for (U i=0;i<1+trial%53;++i) d.Push(float(r.Next()%59000)/31.f);
        d.State(b+r.Next()%4,b+r.Next()%32,r.Next()%11,r.Next(),r.Next(),r.Next(),
                int(r.Next()%21)-10);
        font={float(1+r.Next()%22),float(1+r.Next()%11),float(r.Next()%9)*.25f};
        const float anchors[]={0,.25f,.5f,1.f,-.17f,1.2f};
        std::printf("%u ",trial);
        float x=r.Value(),y=r.Value();
        d.Draw(x,y,anchors[trial%6],anchors[(trial/6)%6]);
        std::putchar('\n');
    }
    return 0;
}
} // namespace driveroverlay
