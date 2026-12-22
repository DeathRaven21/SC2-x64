#include "navspeed_fixture.h"
#include "../src/moho/NavigationFormation.h"
#include "../src/moho/NavigationSpeedCounts.h"
namespace navspeed {
using namespace Moho;
class Agent : public NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    void Table(const Trial& d) {
        detail::NavigationSpeedCounts speeds;
        for (U i=0;i<d.n;++i) {
            float key=floats::FromBits(d.speed[i]);
            Out(speeds.Find(key)==speeds.values.end());
            auto it=speeds.Insert(key,d.initial[i]);
            Out(floats::Bits(it->first));Out(it->second);
        }
        Out(speeds.values.size());
        for (auto& e:speeds.values) { Out(floats::Bits(e.first));Out(e.second); }
        for (auto it=speeds.values.rbegin();it!=speeds.values.rend();++it)
            Out(floats::Bits(it->first));
    }
    void Group(const Trial& d) {
        NavigationGroup group;
        Agent agents[maxEntries];
        auto& s=group.mState;
        group.mForwardDistance=17.5f;group.mFlags=0x31;
        s.mSlots.resize(d.n+1);
        s.mGoalCell={};
        for (U i=0;i<d.n;++i) {
            s.mOrder.push_back(i+1);
            s.mSlots[i+1].mAgent=agents+i;
            agents[i].mSteering.mMaxSpeed=floats::FromBits(d.speed[i]);
        }
        UpdateFormationSpeed(group);
        Out(floats::Bits(group.mForwardDistance));Out(group.mFlags);
    }
};
} // namespace navspeed
int main(int argc,char** argv) { return navspeed::Run<navspeed::Native>(argc,argv); }
