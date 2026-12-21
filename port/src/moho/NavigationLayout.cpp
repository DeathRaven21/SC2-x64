#include "NavigationLayout.h"
#include "GameSort.h"
#include "RotationMath.h"
#include "NavigationGoal.h"
#include "NavigationRouteCost.h"
#include "PathSearch.h"
#include "UnitNavigation.h"
#include <climits>
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
namespace {
using Slot=NavigationGroupSlot;
void Place(Slot& slot,unsigned row,float x,float z) {
    slot.mUnknown09=std::uint8_t(row);
    slot.mOffset=slot.mUnknown14={x,z};
}
} // namespace

void BuildFormationRows(NavigationGroup& group) {
    auto& s=group.mState;
    std::vector<Slot*> members;
    members.reserve(s.mOrder.size());
    const float grid=group.mSlotGridSize;
    float sum=0;
    for (auto i:s.mOrder) {
        auto& slot=s.mSlots[i];
        if (!slot.mAgent) continue;
        sum+=slot.mSize*grid;
        members.push_back(&slot);
    }
    if (members.empty()) return;
    GameSort(members.begin(),members.end(),int(members.size()),
             [](const Slot* a,const Slot* b) { return a->mSize>b->mSize; });

    const float gap=s.mUnknown50;
    // The original truncates the total before the row-width estimate,
    // but keeps the full sum for computing the average footprint.
    float width=std::trunc(sum);
    if (members.size()>4 || members.front()->mSize*grid>gap*2.f) {
        float average=sum/float(members.size());
        if (average>0) width=std::ceil(std::sqrt(width/average)*average);
    }
    // Fill each rank outwards from the central gap. The limit is expanded
    // after each placement so the gap does not consume the unit budget.
    std::size_t next=0;
    unsigned row=0;
    float depth=0;
    while (next<members.size()) {
        auto begin=next;
        depth+=members[next]->mSize*grid;
        float left=-gap*.5f,right=gap*.5f;
        float low=-width*.5f-gap,high=width*.5f+gap;
        bool fullLeft=false,fullRight=false;
        unsigned placedLeft=0,placedRight=0;
        while (!fullLeft || !fullRight) {
            if (!fullLeft) {
                float size=members[next]->mSize*grid,half=size*.5f;
                left-=size;
                if (left<low-half && placedLeft) fullLeft=true;
                else {
                    Place(*members[next++],row,left+half,-(depth-half));
                    if (next==members.size()) break;
                    ++placedLeft;
                    left-=gap;low-=gap;
                }
            }
            if (!fullRight) {
                float size=members[next]->mSize*grid,half=size*.5f;
                right+=size;
                if (right>high+half && placedRight) fullRight=true;
                else {
                    Place(*members[next++],row,right-half,-(depth-half));
                    if (next==members.size()) break;
                    ++placedRight;
                    right+=gap;high+=gap;
                }
            }
        }
        if (next<members.size()) {
            float size=members[next]->mSize*grid,half=size*.5f;
            // A wide last unit can use the remaining space on both sides.
            if (size>gap && std::max(0.f,low-(gap+left))+std::max(0.f,high-(right-gap))>=half) {
                float shift=(right-(left-size-gap))*.5f+left;
                for (auto j=begin;j<next;++j) {
                    auto& slot=*members[j];
                    slot.mOffset.x+=shift;
                    slot.mUnknown14.x=slot.mOffset.x;
                }
                Place(*members[next++],row,shift+left+half,-(depth-half));
            }
            depth+=gap;
        }
        ++row;
    }
    s.mUnknown54=std::uint8_t(row);
    group.mUnknown58=std::max(depth,width);
    s.mUnknown5C=group.mUnknown58*group.mUnknown58;
    group.mFlags=(group.mFlags&~8u)|4;
}

void AssignFormationSlots(NavigationGroup& group) {
    if (group.mFlags&8) return;
    auto& s=group.mState;
    std::vector<NavigationAgent*> byX;
    std::vector<Slot*> slots;
    std::vector<unsigned> rows(s.mUnknown54);
    for (unsigned i:s.mOrder) {
        auto& slot=s.mSlots[i];
        if (!slot.mAgent || slot.mUnknown09>=rows.size()) return;
        ++rows[slot.mUnknown09];
        byX.push_back(slot.mAgent);
        slots.push_back(&slot);
    }
    auto byZ=byX;
    for (auto* slot:slots) slot->mAgent=nullptr;
    float angle=s.mHeading;
    constexpr float halfPi=1.57079637f;
    bool acrossX=(angle>=halfPi*.5f && angle<=2.356194493) ||
                 (angle<=-halfPi*.5f && angle>=-2.356194493);
    bool ascending=acrossX ? angle<0 : angle< -halfPi || angle>halfPi;
    int n=int(byX.size());
    GameSort(byX.begin(),byX.end(),n,[](auto* a,auto* b) {return a->mPosition.x<b->mPosition.x;});
    GameSort(byZ.begin(),byZ.end(),n,[](auto* a,auto* b) {return a->mPosition.z<b->mPosition.z;});
    GameSort(slots.begin(),slots.end(),n,[acrossX](auto* a,auto* b) {
        return acrossX ? a->mGoal.z<b->mGoal.z : a->mGoal.x<b->mGoal.x;
    });
    auto& longitudinal=acrossX ? byX:byZ;
    auto& transverse=acrossX ? byZ:byX;
    unsigned next=0;
    for (unsigned i=0;i<rows.size();++i) {
        unsigned row=ascending?i:unsigned(rows.size()-1-i);
        for (unsigned j=0;j<rows[row];++j)
            longitudinal[next++]->mSteering.mFormationRow=std::uint8_t(row);
    }
    unsigned first=0;
    float inverseGrid=1.f/group.mSlotGridSize;
    for (auto* agent:transverse) {
        float size=agent->mRadius*2*inverseGrid;
        auto width=std::uint8_t(size>=1.f && size<0x1p31f ? int(size):1);
        auto row=agent->mSteering.mFormationRow;
        // Prefer both rank and footprint, then just footprint, then any vacancy.
        for (int pass=0;pass<3;++pass) {
            auto found=std::find_if(slots.begin()+first,slots.end(),[&](auto* slot) {
                return !slot->mAgent && (pass>=1 || slot->mUnknown09==row) &&
                       (pass>=2 || slot->mSize==width);
            });
            if (found==slots.end()) continue;
            (*found)->mAgent=agent;
            agent->mSteering.mGroupIndex=(*found)->mSlotId;
            if (found==slots.begin()+first) ++first;
            break;
        }
    }
    group.mFlags&=~4u;
}

namespace {
float Project(SCoordsVec2 a,SCoordsVec2 b,const NavigationAgent& agent) {
    float dx=b.x-a.x,dz=b.z-a.z;
    float dot=(agent.mPosition.x-a.x)*dx+(agent.mPosition.z-a.z)*dz;
    if (dot<=0) return 0;
    float length=dx*dx+dz*dz;
    return dot>=length ? 1.f : dot/length;
}

void AdjustSpeed(NavigationGroup& group,Slot& slot,float dx,float dz) {
    auto& a=*slot.mAgent;
    auto& s=group.mState;
    auto goal=slot.mGoal;
    float progress=Project(slot.mPrevious,{goal.x-dx,goal.z-dz},a);
    float scale=std::clamp(progress*2.f,(s.mFlags60&2)?1.f:.5f,1.5f);
    if (scale<=1.3f) {
        s.mUnknown75=1;
        if (scale<.8f && a.mDirection.x*dx+a.mDirection.z*dz<0) scale=1;
    }
    if (group.mForwardDistance>a.mSteering.mMaxSpeed && scale>1.15f) scale=1.15f;
    slot.mUnknown2C=scale;
}
} // namespace

void PlaceDirectFormation(NavigationGroup& group) {
    auto& s=group.mState;
    s.mUnknown75=0;s.mUnknown68=0;
    s.mUnknown76=std::uint16_t(group.mAgentCount);s.mUnknown78=0;
    auto p=group.mLeaderPosition;
    float dx=group.mForwardPoint.x-p.x,dz=group.mForwardPoint.z-p.z;
    auto angle=gpg::LoadX87(s.mHeading);
    float sn=float(draw::Sine(angle)),cs=float(draw::Cosine(angle));
    for (unsigned i:s.mOrder) {
        auto& slot=s.mSlots[i];
        auto v=slot.mUnknown14;
        auto& goal=slot.mGoal;
        goal={p.x+(v.z*sn+v.x*cs),p.z+(-v.x*sn+v.z*cs)};
        slot.mPrevious={goal.x+dx,goal.z+dz};
        AdjustSpeed(group,slot,dx,dz);
        slot.mFlags35=(slot.mFlags35&~4u)|1;
    }
}

namespace {
float Interior(float x,int limit) {
    if (x<1) return 1;
    // A position within the last interior cell retains its fraction.
    return x>=float(limit-1) ? float(limit-2):x;
}
SOCellPos Interior(const PathGrid& grid,SOCellPos p) {                         // 0xb54980
    return {std::int16_t(Interior(p.x,grid.width)),std::int16_t(Interior(p.z,grid.height))};
}

void Defer(Slot& slot) {
    slot.mFlags35&=~1u;
    slot.mUnknown34=5;
}

void AdjustLateralOffset(NavigationGroup& group,int balance,float sn,float cs) {
    auto& s=group.mState;
    auto& offset=s.mUnknown68;
    auto span=s.mUnknown64;
    if (s.mUnknown78) {
        if (group.mPlacementFlags&1) return;
        if (balance<0 && offset> -span) offset-=.5f;
        if (balance>0 && offset<span) offset+=.5f;
        return;
    }
    if (offset==0) return;
    float across=offset>0 ? -span:span;
    auto p=group.mLeaderPosition;
    auto test=TruncatedCell({p.x+cs*across,0,p.z+(-sn*across)});
    SOCellPos end;
    if (s.mCosts && PathSearch(*s.mCosts).BeforeBlock(end,group.mLeaderCell,test,s.mLimit) &&
        EstimateCellDistance(end,group.mLeaderCell)<=span) return;
    offset+=offset>0 ? -.5f:.5f;
    if (offset>-.1f && offset<.1f) offset=0;
}
} // namespace

void ClampFormationPosition(const PathGrid& grid,SCoordsVec2& p) {
    p.x=Interior(p.x,grid.width);
    p.z=Interior(p.z,grid.height);
}

void PlaceGridFormation(NavigationGroup& group) {
    auto& s=group.mState;
    bool arrived=group.mPlacementFlags&1;
    float farLimit=group.mUnknown58*2.f+10.f;
    farLimit*=farLimit;
    auto route=s.mRoute.lock();
    auto* directions=route ? route->State().mDirections:nullptr;
    bool checkDirection=directions && s.mUnknown78 && s.mUnknown48>400;
    auto p=group.mLeaderPosition;
    float dx=group.mForwardPoint.x-p.x,dz=group.mForwardPoint.z-p.z;
    float ahead=1;
    if ((!group.mLeader || !(group.mLeader->mFlags&1)) && s.mUnknown48<225)
        ahead=std::max(.1f,s.mUnknown48*(1.f/225.f));
    auto angle=gpg::LoadX87(s.mHeading);
    float sn=float(draw::Sine(angle)),cs=float(draw::Cosine(angle));
    s.mUnknown75=0;s.mUnknown76=s.mUnknown78=0;
    std::uint8_t limit=arrived ? 254:s.mLimit;
    int balance=0;
    for (unsigned i:s.mOrder) {
        auto& slot=s.mSlots[i];auto& a=*slot.mAgent;
        if (arrived && (slot.mFlags35&1)) {
            ++s.mUnknown76;
            continue;
        }
        if (slot.mUnknown34) {
            --slot.mUnknown34;
            continue;
        }
        slot.mUnknown2C=1;
        if (a.mMotionFlags&1) {
            slot.mFlags35&=~1u;
            continue;
        }
        if (a.mFlagsA8&1) {
            Defer(slot);
            continue;
        }
        auto v=slot.mUnknown14;
        if (s.mUnknown68!=0) v.x+=s.mUnknown68;
        SCoordsVec2 goal{p.x+(v.z*sn+v.x*cs),p.z+(-v.x*sn+v.z*cs)};
        auto path=a.FirstRoute();
        auto* costs=path?path->State().mActiveCosts:AgentCosts(a);
        if (costs) ClampFormationPosition(*costs,goal);
        auto target=TruncatedCell({goal.x,0,goal.z});
        SOCellPos end;
        if (costs && PathSearch(*costs).BeforeBlock(end,group.mLeaderCell,target,limit)) {
            target=end;
            goal={float(end.x),float(end.z)};
            ++s.mUnknown78;
            slot.mFlags35|=6;
            if (end.x==group.mLeaderCell.x && end.z==group.mLeaderCell.z) {
                Defer(slot);
                continue;
            }
            float x=slot.mUnknown14.x;
            if (x>0) {
                if (x<=s.mUnknown64) --balance;
            } else if (x>=-s.mUnknown64) ++balance;
        } else slot.mFlags35&=~2u;
        float x=float(target.x-a.mCell.x),z=float(target.z-a.mCell.z);
        slot.mDistanceSquared=x*x+z*z;
        if (slot.mDistanceSquared>s.mUnknown5C+6400.f) {
            Defer(slot);
            continue;
        }
        slot.mGoal=goal;
        slot.mPrevious={goal.x+dx,goal.z+dz};
        if (!arrived) {
            AdjustSpeed(group,slot,dx,dz);
            if (ahead<1) slot.mPrevious={goal.x+dx*ahead,goal.z+dz*ahead};
            if (slot.mUnknown2C==.5f && slot.mDistanceSquared>farLimit) {
                slot.mFlags35&=~1u;
                continue;
            }
        }
        if (checkDirection && a.mSteering.mDistanceSquared>s.mUnknown5C) {
            auto bits=directions->At(ClampToPathGrid(*directions,a.mCell));
            if (!(bits&128)) {
                auto forward=PathDirection(bits);
                SCoordsVec2 delta{slot.mPrevious.x-a.mPosition.x,slot.mPrevious.z-a.mPosition.z};
                NormalizePathDirection(delta);
                if (delta.x*forward.x+delta.z*forward.z<=0) {
                    Defer(slot);
                    continue;
                }
            }
        }
        if (costs && slot.mDistanceSquared>2 && (a.mCell.x!=target.x || a.mCell.z!=target.z)) {
            auto length=arrived || (slot.mFlags35&4) ? INT_MAX:4;
            if (PathSearch(*costs).LineBlocked(Interior(*costs,a.mCell),target,limit,length,1)) {
                slot.mFlags35|=4;
                Defer(slot);
                continue;
            }
        }
        ++s.mUnknown76;
        slot.mFlags35=(slot.mFlags35&~4u)|1;
    }
    AdjustLateralOffset(group,balance,sn,cs);
}

void UpdateFormationSlots(NavigationGroup& group) {
    if (group.mState.mCosts) PlaceGridFormation(group);
    else PlaceDirectFormation(group);
    if (group.mFlags&4) AssignFormationSlots(group);
}
} // namespace Moho
