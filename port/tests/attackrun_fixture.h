#pragma once
#include "flight_fixture.h"
#include "mapplacement_fixture.h"
namespace attackrun {
using namespace flight;
using gpg::Vector3;
struct Sample : Trial {
    placement::Sample map;
    U tick=i%64+10,timer=i%4==0?tick+5:i%4==1?tick:tick-1;
    U turns=i%19==0 ? 217:i%11;
    U kind=i%5==1 ? 2:1;
    bool full=i&1,air=i%4!=3,lead=i%3!=2,translated=i%3!=1,nearby=i%17==0;
    float combatLow=.25f+float(i%7)*.2f,combatHigh=2.5f+float(i%9)*.33f;
    float ahead=i%6 ? .375f+i%9*.075f:0;
    float trigger=i%23?.5f+float(Next()%5)*.75f:28.f;
    float retreat=1.f+float(Next()%6),randomDistance=1.f+float(Next()%15)*.1f;
    float threshold=.45f+float(Next()%11)*.1f;
    float speed=1+float(Next()%40)*.25f,minimum=speed*(.125f+float(i%7)*.1f);
    float factor=1+Random(.45f),close=1+Random(.5f),away=1+Random(.6f);
    float lowHeight=.5f+Random(.4f),highHeight=1+float(Next()%8);
    Vector3 position{7.5f+Random(3.5f),7+Random(3),7.5f+Random(3.5f)};
    Vector3 goal{8+Random(3.5f),6+Random(3),8+Random(3.5f)};
    float hullHeight=i%10*.25f;
    Vector3 before=goal;
    Vector3 forward{Random(1),Random(.3f),Random(1)};
    explicit Sample(U i):Trial(i),map(i) {
        mode=(i+i/8)%8;
        if (i%11==0) position.x=1.25f;
        if (i%13==0) position.z=16.f;
        if (i%19==0) position.x=-.5f;
        if (i%7==0) { goal.x=position.x;goal.z=position.z+3.25f;forward={0,0,1}; }
        if (i%29==0) goal=position;
        if (i%47==0) { speed=0;minimum=0; }
        before=goal;
        if (translated) { before.x-=.125f;before.z+=.25f; }
    }
};
template<class World> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    World world;
    for (U i=0;i<n;++i) {
        Sample s(i);
        std::printf("%u ",i);
        world.Begin(s);
        Vector3 goal{1.75f,2.5f,-3.25f};
        for (U step=0;step<6;++step) {
            world.Run(s.tick+step,s.forward,goal);
            Show(Bits(goal.x));Show(Bits(goal.y));Show(Bits(goal.z));
        }
        world.End();
        std::puts("");
    }
    return 0;
}
} // namespace attackrun
