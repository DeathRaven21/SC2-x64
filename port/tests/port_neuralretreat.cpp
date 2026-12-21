#include "recon_target_host.h"
#include "neural_retreat_fixture.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonNeuralOrders.h"
#include "../src/moho/PlatoonNeuralRetreat.h"
#include "../src/moho/PlatoonSurfaceOrders.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/CommandPath.h"

namespace retreat {
using cmdr::Vec;
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        bool targets=true,defenses=true;
        EntityCategory ParseCategory(const char* name) override {
            EntityCategory c;
            if (!std::strcmp(name,"DEFENSE")) {
                if (defenses) for (int i=2;i<N;++i) c.mSet.Add(32+i);
            } else if (targets) c.mSet.Add(33);
            return c;
        }
    } rules;
    TrialData t;
    HeightMap elevation{256,256};
    STIMap map{elevation};
    std::vector<std::uint8_t> regions=std::vector<std::uint8_t>(256*256),costs=regions;
    PathGrid region{256,256,{0,0},regions.data()},cost{256,256,{0,0},costs.data()};
    PathGrids paths;
    CInfluenceMap influence;
    AiSkirmishDefensivePoint point;
    AiSkirmishBase bases[3];

    explicit Driver(TrialData trial) : reconTarget::Native(trial.Scene()),t(trial) {
        sim.mMap=&map;sim.mRules=&rules;
        rules.targets=t.Targets();rules.defenses=t.Defenses();
        sim.mArmies={nullptr,&game.army};
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        if (t.Threat()) influence.mCells.at(influence.Index(Vec(t.Base(1)))).mObserved.at(1).mValues[0]=15;
        for (U i=0;i<3;++i) {
            bases[i].mState->mActive=t.Active(i);bases[i].mPosition=Vec(t.Base(i));
            strategy.mBases[t.Name(i)]=bases+i;
        }
        point.mPosition=Vec(t.Defense());point.mOccupied=t.Occupied();
        strategy.mDefensivePoints.push_back(&point);
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        Run(game.vm,airOrder::script);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        for (int i=2;i<N;++i) {
            units[i].mArmy=&game.army;
            auto p=t.DefenseUnit(i);
            units[i].mVariable.mTransform28.position=Vec(p);
            entries[i]->Update({{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}});
        }
    }
    void Query() {
        auto p=Vec(t.Sentinel());
        NearestSafeBase(strategy,Vec(t.Origin()),p);
        Show({p.x,p.y,p.z});
    }
    using Role=TrialData::Role;
    void RunRetreat(Role role) {
        Query();
        auto prev=bases[0].mState->mActive;
        bases[0].mState->mActive=false;
        Query();
        bases[0].mState->mActive=prev;
        bool attacked=false,flag74=true;
        if (role==Role::Air) {
            NeuralAirOrders orders(platoon);
            orders.mOrigin={8,2,8};
            if (!t.Strategic()) orders.mStrategy=nullptr;
            NeuralAirRetreat(orders,platoon,Vec(t.Origin()),attacked);
            Value(attacked);Value(orders.mTarget.Get()==units+1);
        } else {
            if (role==Role::Naval) {
                t.WaterGrid(regions.data(),costs.data(),elevation.Data());
                paths.regions.resize(8,&region);paths.costs.resize(8,&cost);
                sim.mPathGrids=&paths;
                actor.mUnitVariable.mMovement=RULEUMT_Water;
                actor.mUnitVariable.mPathMove=PMT_Land_Medium_Water_Surface;
            }
            NeuralSurfaceOrders orders(platoon,role==Role::Naval);
            orders.mOrigin={8,2,8};orders.mSearchRadius=37.5f;
            if (!t.Strategic()) orders.mStrategy=nullptr;
            NeuralSurfaceRetreat(orders,platoon,Vec(t.Origin()),attacked,flag74);
            Value(attacked);Value(orders.mTarget.Get()==units+1);Value(flag74);
        }
        Run(game.vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",Result(game.vm).c_str());
    }
};
} // namespace retreat
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return retreat::Cases<retreat::Driver>(argc>1?std::atoi(argv[1]):512);
}
