#include "unitiface_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/StatValues.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UserUnit.h"

namespace unitiface {
using namespace Moho;
struct Navigator final : IAiNavigator {
    EAiNavigatorStatus status{};
    EAiNavigatorStatus GetStatus() const override { return status; }
    void AbortMove(bool) override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
};
struct Tree final : Stats<StatItem> {};
struct Native {
    NavigationManager manager;
    NavigationAgent* agent=&manager.CreateAgent({5,6},{0,1});
    Navigator nav;
    IUnit base;
    Unit sim;
    UserUnit client;
    IUnit& unit=sim;
    IUnit& user=client;
    void Setup(U status,bool linked,bool shared) {
        sim.mNavigationAgent=linked ? agent:nullptr;
        sim.mNavigator=status ? &nav:nullptr;
        if (status) nav.status=EAiNavigatorStatus(status-1);
        sim.mUnitConstant.mStats=std::make_shared<Tree>();
        client.mUnitConstant.mStats=shared ? sim.mUnitConstant.mStats:std::make_shared<Tree>();
    }
    void Probe() {
        for (IUnit* p:{&base,&unit,&user}) {
            const IUnit* cp=p;
            auto* s=p==&unit ? &sim:nullptr;
            auto* u=p==&user ? &client:nullptr;
            Check(cp->AsUnit()==s && p->AsUnit()==s);
            Check(cp->AsUserUnit()==u && p->AsUserUnit()==u);
            Check(cp->GetNavigationAgent()==(s ? s->mNavigationAgent:nullptr));
            Show(cp->GetNavigationAgent()!=nullptr);
        }
        Show(unit.IsNavigatorIdle());Show(user.IsNavigatorIdle());
    }
    void Stat(bool useUser,Lookup op,const char* path) {
        IUnit& owner=useUser ? user:unit;
        StatItem* item=nullptr;
        switch (op) {
            case Find: item=owner.FindStat(path);break;
            case Create: item=owner.GetStat(path);break;
            case Float: item=owner.GetFloatStat(path);break;
            case String: item=owner.GetStringStat(path);break;
        }
        Check(item==owner.FindStat(path));
        Show(item ? 1+item->mType.load():0);
    }
};
} // namespace unitiface
int main(int argc,char** argv) { return unitiface::Run<unitiface::Native>(argc,argv); }
