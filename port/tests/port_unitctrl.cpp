#include "ai_brain_lua.h"
#include "unitctrl_fixture.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/Unit.h"

namespace unitctrl {
using namespace aibrain64;
struct TransportRules : Catalog {
    EntityCategory transport;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"TRANSPORTATION"));
        Show(0xaaa);
        return transport;
    }
};

struct Native : Host {
    TransportRules catalog;
    RUnitBlueprint bp{"cargo",&catalog};
    Vm game{*this};
    EntityDB db;
    Unit actor,other;
    SimulationCommandSink sink{sim};
    Native() {
        UNIT_RegisterEnums();
        game.Initialize(init);
        auto* L=game.L;
        sim.mLua=L;sim.mEntities=&db;
        sim.mRules=&catalog;
        bp.mBlueprintOrdinal=37;
        other.mConstant.mBlueprint=&bp;
        catalog.transport.mHelper.mRules=&catalog;
        sim.mArmies={&game.army};
        sim.mConsole.mNames={"a","b","c","d"};
        Check(actor.CScriptObject::Attach(Global(L,"actor")));
        Check(other.CScriptObject::Attach(Global(L,"actor2")));
        actor.mConstant.mEntity={target};other.mConstant.mEntity={83};
        actor.mSim=other.mSim=&sim;actor.mArmy=other.mArmy=&game.army;
        Check(db.Index(actor) && db.Index(other));
    }
    ~Native() { db.Unindex(actor);db.Unindex(other); }
    void Fire(const Sample& x) {
        auto& army=game.army;
        auto& a=actor.GetAttributes();
        auto& v=actor.mUnitVariable;
        auto& flags=v.mFlags68;
        auto& mask=army.mVariable.mSetC0;
        mask=BVIntSet{};
        for (U j=0;j<4;++j) if (x.mask&(1u<<j)) mask.Add(j);
        sim.mConsole.mRequesters.clear();
        sim.mConsole.mCheatsEnabled=x.cheats;
        sim.mSync.Init();
        army.mVariable.mUnknown160=x.blocked;
        actor.mVariable.mUnknown115=x.dead;
        actor.mVariable.mUnknown116=false;
        for (U j=0;j<flags.size();++j) flags[j]=(x.flags>>j)&1;
        a.mCommandCaps=ERuleBPUnitCommandCaps(x.commands);
        a.mToggleCaps=ERuleBPUnitToggleCaps(x.toggles);
        a.mFireState=EFireState(x.fire);
        v.mUnknown1C=int(x.scriptBits);
        actor.mParent.Set((x.sel&1)?&other:nullptr);
        v.mUnknown20=(x.sel&2)?1<<14:0;
        catalog.transport.mSet=BVIntSet{};
        if (x.sel&4) catalog.transport.mSet.Add(37);
        v.mUnknown78[0]="old";
        sink.SetCommandSource(x.player);
        Run(game.vm,"result=''");
        doFire(x);
        if (x.repeat) doFire(x);
        for (auto f:flags) Show(f);
        Show(a.mFireState);Show(v.mUnknown1C);Show(actor.mVariable.mUnknown116);
        Show(mask.Count());Show(mask.Contains(x.player));Show(sim.mConsole.mRequesters.size());
        Text(v.mUnknown78[0]);Text(Result(game.vm));
        U digest[4];sim.mSync.Final(digest);
        for (auto v:digest) Show(v);
        Check(!lua_gettop(game.L));
    }
    void doFire(const Sample& x) {
        if (x.kind<10) sink.UnitCommand({target},x.name.c_str(),x.value.c_str());
        else if (x.kind==12) sink.CommandSourceTerminated();
        else if (x.kind==13) sink.QuitGame();
        else {
            auto data=Global(game.L,"data");
            if (x.kind==10) sink.ExecuteLua(x.name.c_str(),data);
            else {
                BVIntSet ids;
                if (x.sel&1) ids.Add(target);
                if (x.sel&2) ids.Add(83);
                if (x.sel&4) ids.Add(69);
                sink.SimCallback(x.name.c_str(),data,ids);
            }
        }
    }
};
} // namespace unitctrl
int main(int argc,char** argv) { return unitctrl::Cases<unitctrl::Native>(argc,argv); }
