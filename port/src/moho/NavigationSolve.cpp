#include "NavigationWave.h"
#include "NavigationIndices.h"
#include <algorithm>

namespace Moho {
SOCellPos NavigationWave::Position(unsigned i) const {
    const auto& g=mField.grid;
    return {std::int16_t(g.origin.x+i%g.width),std::int16_t(g.origin.z+i/g.width)};
}

void NavigationWave::Include(unsigned i) {
    auto p=Position(i);
    mLow.x=std::min(mLow.x,p.x);mHigh.x=std::max(mHigh.x,p.x);
    mLow.z=std::min(mLow.z,p.z);mHigh.z=std::max(mHigh.z,p.z);
}

void NavigationWave::ExpandBounds() {
    const auto& g=mField.grid;
    mLow.x=std::max(0,mLow.x-1);mLow.z=std::max(0,mLow.z-1);
    mHigh.x=std::min(g.width-1,mHigh.x+1);mHigh.z=std::min(g.height-1,mHigh.z+1);
}

bool NavigationWave::CheckStarts(NavigationRoute& route) const {
    const auto& g=mField.grid;
    for (auto& [id,start]:route.State().mStarts) {
        if (start.mCost<0x8000) continue;
        auto p=start.mCell;
        if (!g.Contains(p)) return false;
        auto i=unsigned(p.z-g.origin.z)*g.width+unsigned(p.x-g.origin.x);
        start.mCost=Cost(i);
        if (start.mCost==0xffff) return false;
    }
    return true;
}

bool NavigationWave::ChooseAxes(const NavigationRouteState& s,SOCellPos goal) {
    mXStep=s.mStartMax.x<goal.x-10?12:s.mStartMin.x>goal.x+10?4:16;
    mZStep=s.mStartMax.z<goal.z-10?0:s.mStartMin.z>goal.z+10?8:16;
    return mXStep!=16 || mZStep!=16;
}

void NavigationWave::SetBoundary(SOCellPos goal,bool enable,int& budget) {
    // The cuts are calculated in the original grid coordinates. The two
    // axes deliberately have different endpoint rules.
    auto change=[&](unsigned i) {
        if (Cost(i)!=0xffff) return;
        if (enable) Flags(i)|=1;
        else Flags(i)&=~1u;
    };
    int w=mField.grid.width,h=mField.grid.height;
    if (mXStep!=16) {
        int x=std::clamp(goal.x+(mXStep==4?-5:5),1,w-1);
        for (int z=1;z<h-2;++z) change(z*w+x);
    }
    if (mZStep!=16) {
        int z=std::clamp(goal.z+(mZStep==8?-5:5),1,h-1);
        for (int x=1;x<w;++x) change(z*w+x);
    }
    budget-=w+h;
}

void NavigationWave::Focus(const NavigationRouteState& s,int& budget) {
    mField.flags&=~1u;
    mMode=1;
    auto goal=s.mGoalCell;
    if (!ChooseAxes(s,goal)) { mMode=2;return; }
    for (auto& index:mPending) {
        auto p=Position(index);
        if ((mXStep==4 && p.x<=goal.x) || (mXStep==12 && p.x>=goal.x)
            || (mZStep==0 && p.z>=goal.z) || (mZStep==8 && p.z<=goal.z)) {
            std::swap(mPending[mCursor],index);
            ++mCursor;
        }
    }
    SetBoundary(goal,false,budget);
}

void NavigationWave::Unfocus(const NavigationRouteState& s,int& budget) {
    if (mMode!=1) return;
    mCursor=0;
    mMode=2;
    SetBoundary(s.mGoalCell,true,budget);
}

void NavigationWave::AddPending(unsigned index) {
    // Growth is observable. The original counts the layer as an iteration
    // only if it finishes in the same pending buffer.
    auto n=mPending.size();
    if (n==mPendingLimit) {
        mPendingLimit=n+std::max<std::size_t>(1,n/2);
        nav::Reserve(mPending,mPendingLimit);
    }
    mPending.push_back(index);
}

void NavigationWave::WeightedStep(int& budget) {
    const auto& g=mField.grid;
    const unsigned w=g.width,count=w*g.height;
    auto recalculate=[&](unsigned i) {
        auto neighbor=[&](unsigned other)->Neighbor {
            if (other>=count) return {0xffff,255};
            return {Cost(other),g.data[other]};
        };
        auto cost=Relax(Cost(i),neighbor(i-w),neighbor(i+w),neighbor(i-1),neighbor(i+1));
        SetCost(i,cost);
        return cost;
    };
    bool pending=mFront.empty();
    auto& source=pending?mPending:mFront;
    unsigned first=pending?mCursor:0,n=source.size();
    budget-=int(n);
    // The original reuses the front of the same array for improved costs.
    // Each data dependency is on an equal or lower index.
    unsigned kept=0;
    for (unsigned k=first;k<n;++k) {
        unsigned i=source[k];
        auto old=Cost(i),value=recalculate(i);
        if (old-value>mThreshold) {
            if (pending) nav::Push(mFront,i);
            else mFront[kept++]=i;
            continue;
        }
        Flags(i)|=1;
        for (auto adjacent:{i-w,i+w,i+1,i-1}) {
            if (adjacent>=count) continue;
            if (g.data[adjacent]>=254) SetCost(adjacent,U16(value+1));
            else if ((Flags(adjacent)&3)==3) {
                Flags(adjacent)&=~2u;
                nav::Push(mNeighbors,adjacent);
            }
        }
    }
    source.resize(pending?first:kept);
    budget-=int(mNeighbors.size());
    auto previous=mPendingLimit;
    while (!mNeighbors.empty()) {
        auto i=mNeighbors.back();
        mNeighbors.pop_back();
        Flags(i)|=2;
        auto old=Cost(i),value=recalculate(i);
        if (old==0xffff) {
            Flags(i)&=~1u;
            AddPending(i);
            Include(i);
        } else if (old-value>mThreshold) Enqueue(i);
    }
    mFrontCount=mFront.size();
    if (pending && previous==mPendingLimit) ++mIteration;
}

bool NavigationWave::Solve(NavigationRoute& route,int& budget) {
    auto& s=route.State();
    auto& flags=mField.flags;
    if (mIteration==0) {
        if (Seed(route)) return true;
        auto extent=std::max(mField.grid.width,mField.grid.height);
        mPendingLimit=std::max(mPendingLimit,unsigned(extent));
        nav::Reserve(mPending,mPendingLimit);
    }
    if (flags&2) {
        if (Uniform(route,budget)) return true;
        if (flags&2) return false;
        nav::Resize(mFront,mFrontCount);
    }
    bool track=!(flags&16) && !s.mStarts.empty() && mField.grid.width>15 && mField.grid.height>15;
    do {
        if (mFront.empty() && mPending.empty()) {
            flags|=12;
            break;
        }
        flags&=~4u;
        if ((flags&16) && mIteration>mStopAt && mFront.empty()) {
            if (CheckStarts(route)) { flags|=8;break; }
            flags&=~16u;
            mStopAt=0;
        }
        WeightedStep(budget);
        if (track) {
            if (!(flags&16) && mIteration>=s.mExtent && !mStopAt && mIteration>2 && CheckStarts(route)) {
                flags|=16;
                mStopAt=mIteration+5;
            }
            if (mMode==1) {
                if (flags&1) {
                    Unfocus(s,budget);
                    flags&=~16u;
                    mMode=0;
                } else if ((flags&16) || mIteration>s.mExtent*2 || mCursor==mPending.size()) {
                    Unfocus(s,budget);
                }
            } else if (mMode==0 && mFront.empty() && mIteration>50 && !(flags&16)) {
                Focus(s,budget);
            }
        }
    } while (!s.mRemainingTicks || budget>0);
    if (flags&8) ExpandBounds();
    return (flags&8)!=0;
}
} // namespace Moho
