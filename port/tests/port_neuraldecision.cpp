#include "recon_target_host.h"
#include "neural_decision_fixture.h"
#include "../src/moho/PlatoonNeuralDecision.h"
#include "../src/moho/PlatoonNeuralOrders.h"
#include "../src/moho/PlatoonSurfaceOrders.h"
#include "../src/moho/SimConsole.h"

namespace decision {
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        Data data{};
        EntityCategory ParseCategory(const char* text) override {
            EntityCategory out;
            U mask=data.Mask(text);
            for (U i=0;i<4;++i) if ((mask>>i)&1) out.mSet.Add(33+i);
            return out;
        }
    } rules;
    Data data;
    template<class T> void Set(const char* name,T v) {
        dynamic_cast<TSimConVar<T>&>(*CSimConCommand::Find(name)).Get(sim)=v;
    }
    explicit Driver(Data d) : reconTarget::Native(d.Scene()),data(d) {
        sim.mRules=&rules;rules.data=d;
        game.self.mVictoryCondition=d.Victory();
        Run(game.vm,airOrder::script);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        platoon.mController->mType=ESkirmishPlatoonTaskType(d.Type());
        SIM_RegisterVariables();
        platoon.mFlag130=d.Debug();
        types[0]->mAI.mGuardScanRadius=25.f;
        attacker.mPrimary=attacker.mWeapons.front().get();
        attacker.mPrimary->mEnabled=true;
        attacker.mPrimary->mAttributes.mMaxRadius=d.Range();
        Set(d.Air()?"AI_NeuralCutoffAir":d.Naval()?"AI_NeuralCutoffNaval":"AI_NeuralCutoff",d.Cutoff());
        Set("AI_NeuralUseRandom",d.Random());
        Set(d.Air()?"AI_AnnounceNeuralAirWeights":
            d.Naval()?"AI_AnnounceNeuralNavalWeights":"AI_AnnounceNeuralWeights",d.Announce());
        rng.mTwister.Seed(d.Seed());
    }
    void Choose() {
        const char* argv[]={"scene",data.Option()};
        CommandLine args(2,argv);
        NeuralPlatoonDecision choice;
        choice.mLandFlag74=true;
        std::vector<float> inputs(20);
        inputs[14]=data.Commander()?1.f:0.f;
        auto scores=data.Scores();
        float result;
        U target;
        if (data.Air()) {
            NeuralAirOrders orders(platoon);
            orders.mOrigin={8,4,8};orders.mStrategy=nullptr;
            result=choice.Air(orders,platoon,orders.mOrigin,inputs,scores,&args);
            target=orders.mTarget.Get()?orders.mTarget.Get()->mConstant.mEntity.value:0;
        } else {
            NeuralSurfaceOrders orders(platoon,data.Naval());
            orders.mOrigin={8,4,8};orders.mStrategy=nullptr;orders.mSearchRadius=37.5f;
            result=choice.Surface(orders,platoon,orders.mOrigin,inputs,scores,&args);
            target=orders.mTarget.Get()?orders.mTarget.Get()->mConstant.mEntity.value:0;
        }
        Value(Bits(result));Value(choice.mAction);Value(choice.mAttacked);
        Value(choice.mLandFlag74);Value(target);
        Value(rng.mTwister.mIndex);
        std::printf("[%s] ",platoon.mText134.c_str());
        Run(game.vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",Result(game.vm).c_str());
    }
};
} // namespace decision
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    cmdr::Log log;
    gpg::GetLogBuffer()->AddTarget(&log);
    int result=decision::Cases<decision::Driver>(argc>1?std::atoi(argv[1]):864);
    gpg::GetLogBuffer()->RemoveTarget(&log);
    return result;
}
