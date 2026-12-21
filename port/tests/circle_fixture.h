#pragma once
#include "flight_fixture.h"
#include "mapplacement_fixture.h"
namespace circle {
using namespace flight;
using gpg::Vector3;
struct Dynamics : Trial {
    bool wing=i&1,hoverAttack=(i&6)==4,stopped=i%3==0;
    bool moving=i%5==1,ferry=i%7==5,attacking=i%13==8;
    float mass=2+float(Next()%50)*.5f;
    float attr[3]{1+Random(.65f),1+Random(.45f),1+Random(.5f)};
    float gain[8]{1+Random(.3f),1+Random(.3f),1+Random(.4f),1+Random(.8f),
                  3+Random(1),3+Random(1),3+Random(1),3+Random(1)};
    float wobble=.07f+Random(.04f),rate=.022f+Random(.017f);
    Point inertia{.75f+Random(.6f),1.25f+Random(.75f),.5f+Random(.4f)};
    Point spin=Vector(2),sway=Vector(.1f),swayVelocity=Vector(.02f),swayTarget=Vector(.05f);
    explicit Dynamics(U i):Trial(i+7) {}
    U States() const {
        return (moving?4u:0)|(attacking?8u:0)|(guard?16u:0)|(descending?1024u:0)|
               (ferry?1u<<21:0);
    }
};
struct Data : Trial {
    placement::Sample terrain;
    U tick=15+i%99,expiry=i%3==0?tick+3:i%3==1?tick:0;
    bool change=i%4!=0,turnLeft=i&2,orient=i&4,parallel=i%13==1;
    bool building=i%11==1,repair=i%11==2,hasBuilder=building||repair||i%9==5;
    bool attacker=i%8!=7,enabled=i%10!=4,mobile=i%3!=0,airborne=i&16;
    U kind=i%5==0?0:i%5==1?2:1;
    float radius=.75f+.1f*(i%21),reach=1.75f+.5f*(i%6);
    float attackHeight=1+Next()%9,changeRatio=.25f+Random(.2f),frequency=.45f+Random(.3f);
    float low=.25f+Random(.2f),high=.75f+Random(.2f),cross=.8f+Random(.6f);
    float pace=3+Random(2),cruise=3.5f+Random(3.5f),initial=.65f+Random(.275f);
    Vector3 position{8+Random(2),5+Random(1),8+Random(2)};
    Vector3 goal{8+Random(1),5,8+Random(1)};
    Vector3 center{8+Random(1),5+Random(.25f),8+Random(1)};
    explicit Data(U i) : Trial(i),terrain(i) {
        start=3+Random(1.2f);
        if (i%17==0) goal=center=position;
    }
};
template<class Client> int RunCases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    Client d;
    for (U i=0;i<count;++i) {
        Data test(i);
        std::printf("%u ",i);
        d.Test(test);
        std::puts("");
    }
    return 0;
}
} // namespace circle
