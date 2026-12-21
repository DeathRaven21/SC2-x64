#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"

namespace camfocus {
using floats::Print;
using gpg::Vector3;
using Box=gpg::AxisAlignedBox;
using U=unsigned;
constexpr int side=256;
struct Trial {
    U n;
    Vector3 point;
    Box box;
    float yaw,tilt,distance,lens,seconds,expand;
    bool controller,lockFocus,lockFov,custom;
    Vector3 Unit(U j) const { return point+Vector3{10.f*j,4.f*j,7.f*j}; }
    Box Model() const { return {{-5,-2,-3},{9,6,15}}; }
    float Time() const { return n*.25f+5.f; }
};

template<class Heights,class Test> int Run(int argc,char** argv,Test check) {
    Heights map(side,side);
    for (int z=0;z<map.Height();++z)
        for (int x=0;x<map.Width();++x)
            map.Data()[map.Width()*z+x]=std::uint16_t(64+((x+z*2)%63)*3);
    map.UpdateRanges({0,0,side,side});
    floats::Random r{0x9bd490};
    U n=argc>1 ? std::atoi(argv[1]) : 512;
    for (U i=0;i<n;++i) {
        auto pick=[&](float low,float high) {return low+float(r.Next()%16384)*(high-low)/16384;};
        Trial t{};
        t.n=i;
        t.point={pick(-30,280),pick(0,32),pick(-30,280)};
        t.box={t.point,t.point+Vector3{pick(1,128),pick(1,64),pick(1,116)}};
        t.yaw=pick(-13,13);
        t.tilt=pick(.2f,1.52f);
        t.distance=pick(16,260);
        t.lens=pick(.6f,1.4f);
        t.seconds=i&1?pick(.1f,4):0;
        t.expand=i%7 ? 30 : pick(0,52);
        t.controller=i&2;
        t.lockFocus=i%11==0;
        t.lockFov=i%9==0;
        t.custom=i%13==4;
        Print(i);
        check(t,map);
        std::puts("");
    }
    return 0;
}

template<class Driver> void Exercise(Driver& d,const Trial& t) {
    d.FocusPosition(t.point,t.seconds);
    d.Report();
    d.FocusBounds(t.box,t.seconds);
    d.Report();
    d.FocusEntity(t.seconds);
    d.Report();
    d.Move(t);
    d.Report();
    d.MoveFov(1.15f,t.seconds);
    d.Report();
    d.MoveRange(43.f,t.seconds);
    d.Report();
    d.Rates(.2f,-.8f);
    d.Zoom(t.distance,.75f);
    d.Report();
    d.Select(0,t.seconds,false);
    d.Report();
    d.Select(15,t.seconds,true);
    d.Report();
    d.Next();
    d.Report();
    d.Expire(2);
    d.Next();
    d.Report();
    d.Select(11,t.seconds,false);
    d.Report();
    d.Select(11,t.seconds,true);
    d.FocusBounds(t.box,0);
    d.Report();
    d.Select(9,t.seconds,true);
    d.Stop();
    d.Report();
    d.Next();
    d.Expire(0);
    d.Expire(3);
    d.Next();
    d.Report();
}
} // namespace camfocus
