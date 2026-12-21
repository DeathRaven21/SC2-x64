#include "unit_methods.h"
#include "unitactivity_fixture.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitActivityLua.h"

namespace unitactivity {
using namespace unitmethods64;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native : Scene<UnitActivityBindings> {
    Agent agent;
    CUnitCommand command;
    CUnitCommandQueue queue{&actor};
    Native() : Scene("GetCurrentExperience",init) {}
    ~Native() {
        actor.mNavigationAgent=nullptr;
        actor.mCommandQueue=nullptr;
        queue.mCommands.clear();
    }
    void Play(const Trial& t) {
        actor.mCommandQueue=t.queue ? &queue:nullptr;
        queue.mCommands.clear();
        if (t.queue>=2) {
            queue.mCommands.emplace_back(t.queue==3?&command:nullptr);
            queue.mCommands.emplace_back(&command);
        }
        auto& attrs=actor.GetAttributes();
        attrs.mCommandCaps=ERuleBPUnitCommandCaps(t.caps);
        attrs.mToggleCaps=ERuleBPUnitToggleCaps(t.toggles);
        actor.mNavigationAgent=t.mode?&agent:nullptr;
        auto& data=actor.mUnitVariable;
        data.mPathMove=EPathMoveType(t.path);
        data.mUnknown04[1]=int(t.inv);data.mUnknown04[2]=int(t.stun);
        data.mUnknown18=t.experience;
        data.mUnknown20=std::int64_t(std::uint64_t(t.mask)<<32|t.base);
        auto& f=data.mFlags68;
        for (U j=3;j<=7;++j) f[j]=(t.mask>>j)&1;
        actor.mVariable.mUnknown116=false;
        agent.mFlagsA0=t.mask;agent.mSteering.mFlags21=t.base;
        agent.mSteering.mSpeed=-2.125f;
        Sample();
        Show(U(data.mUnknown04[1]),U(data.mUnknown04[2]),U(data.mUnknown20),U(data.mUnknown20>>32),
             f[3],f[4],f[6],f[7],actor.mVariable.mUnknown116,agent.mFlagsA0,agent.mSteering.mFlags21,
             floats::Bits(agent.mSteering.mSpeed));
    }
};
} // namespace unitactivity
int main(int argc,char** argv) { return unitactivity::Run<unitactivity::Native>(argc,argv); }
