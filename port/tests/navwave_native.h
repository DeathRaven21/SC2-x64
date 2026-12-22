#pragma once
#include "navwave_fixture.h"
#include "../src/moho/NavigationIndices.h"
#include "../src/moho/NavigationWave.h"

namespace navwave {
using namespace Moho;
struct Native {
    NavigationWave wave;
    PathGrid grid;
    struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override {} } route;
    explicit Native(const Case& d) : grid{width,height,{d.origin.x,d.origin.z},d.bytes} {
        route.State().mActiveCosts=&grid;
        route.State().mGoalCell={d.goal.x,d.goal.z};
        wave.Reset();
    }
    void Calculate(const Case& d) {
        auto e=[](Edge a)->NavigationWave::Neighbor { return {a.cost,a.terrain}; };
        Out(wave.Combine(e(d.n),e(d.w)));
        Out(wave.Relax(d.current,e(d.n),e(d.s),e(d.w),e(d.e)));
    }
    void Indices(U op,U n,U salt) {
        auto& v=wave.mFront;
        auto old=v.size();
        if (!op) nav::Reserve(v,n);
        else nav::Resize(v,op==1 ? old+n : n);
        for (auto i=old;i<v.size();++i) v[i]=salt+U(i);
        List(v);
    }
    void Seed() { Out(wave.Seed(route)); }
    void List(const std::vector<unsigned>& v) {
        Out(v.size());Out(v.capacity());
        for (U n:v) Out(n);
    }
    void Dump() {
        Out(Pack({wave.mLow.x,wave.mLow.z}));Out(Pack({wave.mHigh.x,wave.mHigh.z}));
        Out(wave.mNeighbors.size());
        Out(wave.mCursor);Out(wave.mMode);Out(wave.mXStep);Out(wave.mZStep);
        auto& g=wave.mField.grid;
        Out(g.width|(U(g.height)<<16));Out(g.width*g.height);Out(Pack({g.origin.x,g.origin.z}));
        Out(wave.mFrontCount);Out(wave.mIteration);Out(wave.mField.flags);
        Out(wave.mStopAt);Out(wave.mProgress);
        List(wave.mNeighbors);List(wave.mPending);List(wave.mFront);
        std::fwrite(wave.mBytes.data(),1,wave.mBytes.size(),stdout);
    }
};
} // namespace navwave
