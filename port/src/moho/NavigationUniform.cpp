#include "NavigationWave.h"
#include "PathGridLine.h"
#include "PathSearch.h"
#include <algorithm>

namespace Moho {
void NavigationWave::Trace(unsigned i,SOCellPos goal,int limit) {
    if (!(Flags(i)&4)) return;
    Flags(i)&=~4u;
    auto p=Position(i);
    if (p.x==goal.x && p.z==goal.z) return;
    SCoordsVec2 dir{float(p.x-goal.x),float(p.z-goal.z)};
    NormalizePathDirection(dir);
    float length=limit>0?float(limit-mIteration)+1.f:1000.f;
    SOCellPos target{std::int16_t(p.x+dir.x*length),std::int16_t(p.z+dir.z*length)};
    const auto& g=mField.grid;
    unsigned w=g.width,count=w*g.height;
    GridLine line(p,target);
    if (line) line.Next();
    for (;line;line.Next()) {
        auto cell=line.Point();
        // The ray iterator computes its flat offset directly from the
        // coordinates, independently of the origin used in Position().
        auto j=unsigned(cell.z)*w+unsigned(cell.x);
        if (j>=count) break;
        if (g.data[j]>=254) {
            if (j<w || j>count-w || j%w==w-1 || j%w==0) break;
        } else {
            if (!(Flags(j)&4)) break;
            Flags(j)&=~4u;
        }
    }
}

bool NavigationWave::Uniform(NavigationRoute& route,int& budget) {
    auto& s=route.State();
    const auto& g=mField.grid;
    auto goal=s.mGoalCell;
    unsigned w=g.width,count=w*g.height;
    auto& flags=mField.flags;
    int limit=std::min(80,s.mExtent);
    mPending.clear();
    unsigned kept=mIteration>0?mFrontCount:0;
    // A prefix of the frontier is reserved for the weighted pass. The
    // remaining entries are overwritten by the following breadth layer.
    if (!mIteration) {
        for (auto i:mFront) {
            if (g.data[i]<2 || g.data[i]>=254) continue;
            Flags(i)&=~1u;
            mFront[kept++]=i;
            ++mProgress;
        }
    }
    do {
        if ((flags&16) && mIteration>=mStopAt) {
            if (CheckStarts(route)) { flags=Byte((flags&~2u)|8);break; }
            flags&=~16u;
            mStopAt=0;
        }
        if (!mNeighbors.empty()) {
            mFront.resize(kept);
            mFront.insert(mFront.end(),mNeighbors.begin(),mNeighbors.end());
            mFrontCount=mFront.size();
            mNeighbors.clear();
        }
        budget-=int(mFrontCount-kept);
        for (unsigned k=kept;k<mFrontCount;++k) {
            auto i=mFront[k];
            if (!(Flags(i)&4) || g.data[i]>1) {
                if ((Flags(i)&4) && i>=w && i<=count-w && i%w!=0 && i%w!=w-1) {
                    for (auto j:{i-1,i+1,i-w,i-w+1,i-w-1,i+w,i+w+1,i+w-1}) {
                        if (g.data[j]==1 && (Flags(j)&2)) {
                            Trace(i,goal,limit);
                            break;
                        }
                    }
                }
                if (g.data[i]<254 && (Flags(i)&1)) {
                    Flags(i)=Byte((Flags(i)&~5u)|2);
                    mFront[kept++]=i;
                    ++mProgress;
                }
                continue;
            }
            Flags(i)=Byte((Flags(i)&~8u)|1);
            SetCost(i,U16(mIteration/2));
            for (auto j:{i-w,i+w,i+1,i-1}) {
                if (j>=count) continue;
                if (!(Flags(j)&4)) {
                    if (g.data[j]<254 && (Flags(j)&1)) {
                        Flags(j)&=~1u;
                        AddPending(j);
                    }
                } else if (Flags(j)&2) {
                    Flags(j)&=~2u;
                    mNeighbors.push_back(j);
                }
            }
        }
        if (mNeighbors.empty()) { flags&=~2u;break; }
        ++mIteration;
        if (!(flags&16) && mIteration>=s.mExtent && !mStopAt && mIteration>2 && CheckStarts(route)) {
            flags|=16;
            mStopAt=mIteration+5;
        }
        if (mIteration>limit) {
            for (auto i:mNeighbors) {
                if (g.data[i]<254 && (Flags(i)&1)) {
                    Flags(i)=Byte((Flags(i)&~5u)|2);
                    AddPending(i);
                }
            }
            mNeighbors.clear();
            flags&=~2u;
            break;
        }
    } while (!s.mRemainingTicks || budget>0);

    mFrontCount=kept;
    if (!mPending.empty()) {
        mFront.resize(kept);
        mFront.insert(mFront.end(),mPending.begin(),mPending.end());
        mFrontCount=mFront.size();
        mPending.clear();
    }
    if (!(flags&2)) {
        mNeighbors.clear();
        if (!mFrontCount) flags|=12;
        for (unsigned k=0;k<mFrontCount;++k) Flags(mFront[k])|=2;
    }
    if (!(flags&2) || (s.mFlags19&1)) {
        mLow.x=std::max(0,goal.x-mIteration);
        mLow.z=std::max(0,goal.z-mIteration);
        mHigh.x=std::min(g.width-1,goal.x+mIteration);
        mHigh.z=std::min(g.height-1,goal.z+mIteration);
    }
    return flags&8;
}
} // namespace Moho
