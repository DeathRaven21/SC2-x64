#include "NavigationManager.h"
#include "NavigationContact.h"
#include "NavigationFormation.h"
#include "NavigationSteer.h"
#include "../gpg/FloatMath.h"
#include <cmath>

namespace Moho {
namespace {
void Pair(void*,NavigationAgent& a,NavigationAgent& b) {
    ResolveContact(a,b);
}

void Integrate(NavigationAgent& a,float dt) {
    auto& step=a.mDisplacement;
    bool moved=!(a.mSteering.mFlags21&1) && AdvanceNavigationAgent(a,dt);
    if (a.mUnknownF2) {
        if (a.mUnknownF2>1) {
            float factor=1.f/float(a.mUnknownF2);
            a.mPush.x*=factor;
            a.mPush.z*=factor;
        }
        step.x+=a.mPush.x;
        step.z+=a.mPush.z;
        moved=true;
    }
    auto& correction=a.mCorrection;
    if (a.mFlagsA0&4) correction={};
    else {
        float squared=correction.x*correction.x+correction.z*correction.z;
        if (squared>1.e-6f) {
            if (squared>10000) {
                float inv=1.f/std::sqrt(squared);
                correction.x=correction.x*inv*100;
                correction.z=correction.z*inv*100;
            }
            if (!(a.mFlagsA0&2)) {
                if (a.mUnknownA4>=1.f) correction={};
                else {
                    correction.x-=correction.x*a.mUnknownA4;
                    correction.z-=correction.z*a.mUnknownA4;
                }
            }
            step.x+=correction.x*dt;
            step.z+=correction.z*dt;
            moved=true;
        }
    }
    a.mPositionFlags&=~2u;
    if (moved) a.StorePosition({step.x+a.mPosition.x,a.mPosition.y,step.z+a.mPosition.z});
    a.mUnknownF0=0;
    if (a.mUnknownF2) {
        a.mUnknownF2=0;
        a.mPush={};
    }
    a.RecheckCell(false);
    if ((a.mPositionFlags&2) && a.mIndex)
        a.mIndex->Move(a,{gpg::LoadX87(a.mPosition.x),gpg::LoadX87(a.mPosition.z)});
}
} // namespace

void NavigationManager::Tick(float dt) {
    // Retiring a group also detaches its members before pair generation.
    for (std::size_t i=0;i<mGroupOrder.size();) {
        auto id=mGroupOrder[i];
        auto& group=*mGroups[id];
        if (TickFormation(group,dt)) RemoveGroup(id);
        else ++i;
    }
    for (unsigned plane=0;plane<5;++plane) Layer(plane).BeginPairs();
    for (auto id:mAgentOrder) {
        auto& agent=*mAgents[id];
        if (agent.mBucketId==0xffff) continue;
        agent.mDisplacement={};
        agent.mIndex->Pairs(agent,Pair,nullptr);
    }
    for (auto id:mAgentOrder) {
        auto& agent=*mAgents[id];
        agent.mPositionFlags&=~1u;
        if (agent.mBucketId!=0xffff) Integrate(agent,dt);
    }
}
} // namespace Moho
