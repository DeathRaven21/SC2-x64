#include "ai_brain_lua.h"
#include "brainlife_fixture.h"
#include "../src/moho/AiPersonality.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "gpg/Log.h"
#include <windows.h>

namespace brainlife {
using namespace aibrain64;
struct Logger final : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
static void Counts() {
    Show(CAiBrain::InstanceCount());
    Show(CAiPersonality::InstanceCount());
    Show(CScriptObject::InstanceCount());
}
struct Native final : SimArmy {
    ScriptState vm;
    Sim sim;
    std::unique_ptr<AiSkirmishGlobalUtility> owner;
    std::unique_ptr<CAiBrain> brain;
    const char* argument;
    Sim* GetSim() const override { return const_cast<Sim*>(&sim); }
    const char* GetCreateArgument() const override { return argument; }
    CAiBrain* GetBrain() const override { return brain.get(); }
    CArmyStats* GetStats() override { return nullptr; }
    static void TracePersonality(CAiPersonality& p) {
        auto ref=p.GetDerivedObjectRef();
        Check(ref.mObj==&p && ref.mType==gpg::RTYPE_Of<CAiPersonality>());
        Text(p.mPersonalityName.c_str());Text(p.mChatPersonality.c_str());
        auto pairs=[](const auto& data) {
            for (auto pair:data) {
                Show(floats::Bits(pair.first));
                Show(floats::Bits(pair.second));
            }
        };
        pairs(p.mPreferences);
        for (auto& text:p.mFavouriteStructures) Text(text.c_str());
        pairs(p.mUnitEmphasis);
        for (auto& text:p.mFavouriteUnits) Text(text.c_str());
        pairs(p.mBehaviour);
        Show(floats::Bits(p.mWeight));
    }
    static void Defaults() {
        {
            CAiPersonality p;
            TracePersonality(p);
            CAiBrain blank;
            Check(!blank.mArmy && !blank.mSim && !blank.mPersonality);
            for (auto* stage:blank.mTaskStages) Check(!stage);
            Counts();
        }
        Counts();
        std::putchar('\n');
    }
    explicit Native(U i) : argument(Argument(i)) {
        Run(vm,"i="+std::to_string(i)+"\n"+init);
        sim.mLua=vm.Get();
        mVariable.mPersonality=Human(i) ? "HuMaN":"AI";
        brain=std::make_unique<CAiBrain>(*this);
        brain->SetSkirmishOwner(owner);
        Check(brain->mArmy==this && !brain->mCurrentEnemy && brain->mSim==&sim);
        Check(!brain->mCommandSpending && !brain->GetSkirmishConditions());
    }
    void Trace() {
        for (auto* stage:brain->mTaskStages) {
            Check(stage && stage->mRunning.Empty() && stage->mWaiting.Empty());
            Show(stage->mUnk10);
            stage->Tick();
        }
        Counts();
        auto* p=dynamic_cast<CAiPersonality*>(brain->mPersonality);
        Check(p && p->mSim==&sim);
        TracePersonality(*p);
        auto* L=vm.Get();
        Show(lua_gettop(L));
        lua_settop(L,0);
        Check(brain->Table().Push());lua_setglobal(L,"brain");
        Check(p->Table().Push());lua_setglobal(L,"personality");
        brain->OnCreate();
        brain->OnSpawnPreBuiltUnits();
        Run(vm,"report()");
        Text(Result(vm).c_str());
    }
    void Destroy(U) { brain.reset();Counts(); }
};
} // namespace brainlife

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    using namespace brainlife;
    CAiBrain::RegisterReflection();
    CAiPersonality::RegisterReflection();
    Check(gpg::RTYPE_Of<SValuePair>()->mSize==8);
    Check(!std::strcmp(gpg::RTYPE_Of<SValuePair>()->GetName(),"SValuePair"));
    Check(!std::strcmp(gpg::RTYPE_Of<CAiPersonality>()->GetName(),"CAiPersonality"));
    Check(gpg::RTYPE_Of<CAiPersonality>()->mSize==sizeof(CAiPersonality));
    Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    int result=Cases<Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    return result;
}
