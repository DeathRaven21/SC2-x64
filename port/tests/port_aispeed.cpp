#include "aispeed_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Unit.h"

namespace aispeed {
using namespace Moho;
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
template<class T> struct Navigator final : T {
    void AbortMove(bool) override { std::abort(); }
};

struct Native {
    Unit unit;
    Agent agent;
    Navigator<CAiNavigatorLand> land;
    Navigator<CAiNavigatorAir> air;
    void Init(bool flying,bool attached,U status,State before) {
        CAiNavigatorImpl* nav=&land;
        if (flying) nav=&air;
        nav->mUnit=&unit;
        nav->mStatus=EAiNavigatorStatus(status);
        unit.mNavigator=nav;
        unit.mNavigationAgent=attached ? &agent:nullptr;
        agent.mFlags=std::uint8_t(before.flags);
        agent.mUnknown50=floats::FromBits(before.value50);
        agent.mUnknown6C=floats::FromBits(before.value6c);
    }
    U Through() const { return unit.mNavigator->GetSpeedThroughGoal(); }
    U Status() const { return U(unit.mNavigator->GetStatus()); }
    void Set(bool value) { unit.mNavigator->SetSpeedThroughGoal(value); }
    State Values() const {
        return {agent.mFlags,floats::Bits(agent.mUnknown50),floats::Bits(agent.mUnknown6C)};
    }
};
} // namespace aispeed

int main(int argc,char** argv) {
    return aispeed::Run<aispeed::Native>(argc,argv);
}
