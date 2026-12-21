#include "ai_brain_lua.h"
#include "armydebugstats_fixture.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"

namespace armydebugstats {
using namespace aibrain64;
struct Native {
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    CArmyStats& stats=army.stats;
    CUnitCommand command;
    CUnitCommandQueue queue;
    Unit unit;
    CPlatoon platoon;

    explicit Native(const Trial& q) {
        sim.mEntities=&db;
        unit.mArmy=&army;
        unit.mStatsName=q.unit;
        unit.mConstant.mEntity.value=1;
        unit.mUnitVariable.mUnknown20=q.Mask();
        if (q.Queue()) unit.mCommandQueue=&queue;
        if (q.Queue()>=2) queue.mCommands.emplace_back(q.Queue()==2 ? nullptr:&command);
        platoon.mSim=&sim;
        platoon.mArmy=&army;
        platoon.mUniqueName=q.platoon;
        platoon.mAI=q.plan;
        army.mPlatoons.push_back(&platoon);
        if (q.Assigned()) platoon.Assign(unit,ESquadClass(q.Squad()));
    }
    ~Native() {
        unit.mCommandQueue=nullptr;
        unit.mPlatoon=nullptr;
    }
    void Categories(const Trial& q) {
        EntityCategory remove;
        auto& c=army.mVariable.mCategories;
        q.Categories([&](U i,U value) { (i==2 ? remove:c[i]).mSet.Add(value); });
        army.RestrictAvailableUnits(remove);
        for (auto* item:{&c[0],&c[1],&remove}) {
            Show(item->mSet.mFirstWord);
            Show(U(item->mSet.mWords.size()));
            for (auto word:item->mSet.mWords) Show(word);
        }
    }
    static void Dump(StatItem* p) {
        Item(p->mName.c_str(),p->mType.load(),p->mMode.load(),p->mValue.load(),p->mString.c_str());
        for (auto* c=p->FirstChild();c;c=c->NextSibling()) Dump(c);
    }
    void Strings(const Trial& q) {
        auto* key="State_Focus";
        if (q.i%2) stats.Set(key,int(q.i));
        auto* raw=stats.GetStringItem(key);
        SetStatMode(*raw,STAT_PULSE_TICK);
        Dump(raw);
        Check(stats.CachedString(key)==raw);
        Dump(raw);
        SetStatMode(*raw,STAT_PULSE_FRAME);
        stats.Set(key,q.plan);
        Dump(raw);
        stats.Set(key,q.platoon);
        Dump(raw);
    }
    void Enable() {
        army.WritePlatoonStats(unit);
        unit.EnsureLifecycle().mUnknown9AA=true;
    }
    void Detach() {
        army.RemoveFromPlatoon(unit);
        unit.mUnitVariable.mUnknown20=std::int64_t(1)<<4;
        unit.mCommandQueue=nullptr;
    }
    void Write() {
        WriteUnitAIStats(unit);
        Dump(stats.Root());
    }
};
} // namespace armydebugstats
int main(int argc,char** argv) {
    return armydebugstats::Cases<armydebugstats::Native>(argc,argv);
}
