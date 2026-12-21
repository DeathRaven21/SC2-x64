#pragma once
#include "animcontrol_fixture.h"

namespace poseplay {
using namespace animtest;
using floats::Bits;

struct Source {
    int id;
    U mode;
    float previous,time,weight,rate;
    bool usePrevious;
};
struct User {
    unsigned id,startTick;
    float rate;
    bool loop;
};

template<class Driver> void Timeline(const std::string& path,const std::string& name,bool valid) {
    Check(valid);
    Driver d(path,name,1.f+float(trial%4)*.25f);
    U mask=trial%16;
    for (int i=-2;i<=6;++i) {
        U key=U(i+2);
        for (U side=0;side<2;++side) {
            if ((mask==0 && side) || (mask==1 && !side)) continue;
            if ((key+trial+side)%3==0) continue;
            float t=float(i)*.7f+float(side);
            float w=(key+trial)%5==1 ? 0 : float((key+side)%4)*.25f;
            d.Add(side,{i,(key+side)%4,-t-.3f,t,w,key%2 ? -1.f : .75f,bool((trial+key)&2)});
        }
    }
    for (int pass=0;pass<2;++pass) {
        d.Merge();
        for (float fraction:{0.f,.25f,.7f,1.f,1.2f}) {
            Emit(Bits(d.Interpolate(fraction)));
            d.Snapshot(false);
        }
        for (unsigned i=0;i<6;++i) {
            d.Fade(i==0 ? .2f : .1f);
            d.Snapshot(false);
        }
    }
    unsigned tick=trial%7 ? trial*100+300 : (trial%3 ? 0x90000000u : 0xffffff00u);
    auto sync=[&](std::initializer_list<int> ids) {
        std::vector<User> items;
        int i=0;
        for (int id:ids) {
            items.push_back({U(id),tick-10+U(i*3),float(id)*.25f,bool((i+trial)&1)});
            ++i;
        }
        d.Users(items);
        for (auto dt:{0u,1u,6u,10u,1000u}) {
            Emit(d.UserTimes(tick+dt,dt==1 ? .875f : .3f));
            d.Snapshot(true);
        }
    };
    sync({});
    sync({2,4,6});
    sync({2,4,6,8});
    sync({1,2,4,6,8});
    sync({2,3,6,7,8});
    sync({-1,0,2,3,4,5});
    sync({-1,0,2});
    sync({-1,-1,0,7});
    sync({});
}
} // namespace poseplay
