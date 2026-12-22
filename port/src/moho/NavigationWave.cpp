#include "NavigationWave.h"
#include "NavigationIndices.h"
#include <algorithm>
#include <cmath>

namespace Moho {
namespace {
using U16=NavigationWave::U16;
using Neighbor=NavigationWave::Neighbor;
unsigned Sum(Neighbor n) { return unsigned(n.distance)+n.terrain; }
} // namespace

U16 NavigationWave::Combine(Neighbor a,Neighbor b) {
    float x=float(Sum(a)),z=float(Sum(b));
    float mixed=(std::max(x,z)+std::min(x,z)*.41421353816986084f)*.7071067690849304f;
    return U16(std::lrintf(mixed));
}

U16 NavigationWave::Relax(U16 current,Neighbor north,Neighbor south,Neighbor west,Neighbor east) {
    if (north.terrain==1 && south.terrain==1 && west.terrain==1 && east.terrain==1)
        return U16(1+std::min({current,north.distance,south.distance,west.distance,east.distance}));
    bool horizontal=west.distance!=0xffff || east.distance!=0xffff;
    bool vertical=north.distance!=0xffff || south.distance!=0xffff;
    auto x=Sum(west)<=Sum(east)?west:east;
    auto z=Sum(north)<=Sum(south)?north:south;
    U16 result=0xffff;
    if (horizontal && vertical)
        result=std::min(Combine(x,z),U16(std::min(Sum(x),Sum(z))));
    else if (horizontal) result=U16(Sum(x));
    else if (vertical) result=U16(Sum(z));
    return std::min(current,result);
}

void NavigationWave::Reset() {
    mLow=mHigh={-1,-1};
    mField.flags=(mField.flags&~30u)|1;
    mNeighbors.clear();mPending.clear();mSavedCount=0;
    mCursor=mMode=0;
    mXStep=mZStep=16;
    mIteration=mStopAt=mProgress=0;
}

void NavigationWave::Resize(const PathGrid& grid) {
    mBytes.assign(std::size_t(grid.width)*grid.height*3,0xff);
    mField.grid=grid;mField.packedCosts=mBytes.data();
    mFront.clear();mFrontCount=0;
    nav::Reserve(mFront,8u*std::max(grid.width,grid.height));
}

void NavigationWave::Enqueue(unsigned i) {
    if (!(Flags(i)&1)) return;
    Flags(i)&=~1u;
    nav::Push(mFront,i);
    ++mFrontCount;
}

bool NavigationWave::Seed(NavigationRoute& route) {
    mField.flags&=~12u;
    mPending.clear();
    auto* g=route.State().mActiveCosts;
    if (!g || !g->data) return true;
    auto w=g->width,h=g->height;
    mNeighbors.clear();
    nav::Reserve(mNeighbors,4u*std::max(w,h));
    Resize(*g);
    auto p=route.State().mGoalCell;
    if ((p.x==-1 && p.z==-1) || !g->Contains(p)) return true;
    mLow=mHigh=p;
    int x=p.x-g->origin.x,z=p.z-g->origin.z;
    int center=z*w+x;
    auto add=[&](int i,int probe) {
        if (i!=center && g->data[i]>=254) return;
        SetCost(i,0);
        Enqueue(i);
        if (probe<int(w)*h && g->data[probe]==1) mField.flags|=2;
    };
    add(center,center);
    // The first two tests for uniform terrain sample east, even while
    // seeding the northern cells. Preserve this asymmetry and visit order.
    if (z>0) add(center-w,center+1);
    if (x+1<w-1 && z>0) add(center-w+1,center+1);
    if (x>0 && z>0) add(center-w-1,center-w-1);
    if (z<h-1) add(center+w,center+w);
    if (x+1<w-1 && z<h-1) add(center+w+1,center+w+1);
    if (x>0 && z<h-1) add(center+w-1,center+w-1);
    if (x>0) add(center-1,center-1);
    if (x+1<w-1) add(center+1,center+1);
    return false;
}
} // namespace Moho
