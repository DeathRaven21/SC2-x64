#include "armystats_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include <memory>
#include <thread>

namespace armytest {
using namespace Moho;
struct Rules : RRuleGameRules {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ++ordinal; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Blueprint final : RUnitBlueprint {
    inline static Rules rules;
    Blueprint() : RUnitBlueprint("test",&rules) {}
};
struct Native {
    CArmyStats stats;
    std::map<std::string,CArmyStatItem*> cached;
    auto* Root() { return stats.Root(); }
    auto* Raw(const char* name) { return stats.GetItem(name,false); }
    CArmyStatItem* Apply(const char* name,U op,int n,float f) {
        switch (op) {
            case 0: return stats.GetItem(name);
            case 1: return stats.GetFloatItem(name);
            case 2: return stats.CachedInt(name);
            case 3: return stats.CachedFloat(name);
            case 4: {
                auto* item=stats.Find(name);
                if (item) cached.emplace(name,item);
                return item;
            }
            case 5: stats.Set(name,n); break;
            case 6: stats.Set(name,f); break;
            case 7: stats.Add(name,n); break;
            case 8: stats.Add(name,f); break;
            case 9: stats.SetGreaterOf(name,n); break;
            case 10: stats.SetGreaterOf(name,f); break;
            case 11: stats.GetFloatItem(name)->Add(f); break;
        }
        return Raw(name);
    }
    Values Read(StatItem* p) { return {p->mType.load(),p->mMode.load(),U(p->mValue.load())}; }
    void Mode(StatItem* p,int mode) { SetStatMode(*p,EPulseMode(mode)); }
    void Print(StatItem* p) {
        auto v=Read(p);
        std::printf("[%s %d %d %08x",p->mName.c_str(),v.type,v.mode,v.bits);
        for (auto* i=p->FirstChild();i;i=i->NextSibling()) Print(i);
        std::printf("]");
    }
    void ByBlueprint(CArmyStatItem* p,U cycle) {
        auto bp=std::make_unique<Blueprint[]>(entries);
        EntityCategory category;
        auto& map=p->mByBlueprint;
        for (U i=0;i<entries;++i) {
            U j=(i*13)%entries;
            bp[j].mBlueprintOrdinal=int(j+7);
            if ((j+cycle)%3) category.Add(bp[j]);
            map.emplace(&bp[j],float(j)*.75f);
        }
        floats::Print(p->GetBlueprintStat(category));
        category.mHelper.mRules=&Blueprint::rules;
        floats::Print(p->GetBlueprintStat(category));
        for (U i=0;i<entries/2;++i) {
            auto it=map.begin();
            std::advance(it,(i*7+cycle)%map.size());
            map.erase(it,std::next(it));
            floats::Print(p->GetBlueprintStat(category));
        }
        map.clear();
        floats::Print(p->GetBlueprintStat(category));
    }
    void Validate() {
        auto copy=cached;
        for (auto& e:copy) {
            Check(stats.Find(e.first.c_str())==e.second);
            Check(!copy.emplace(e.first,e.second).second);
        }
        stats.Set("Disposal_Leaf",72);
        stats.Remove("Disposal");
        Check(!stats.Find("Disposal_Leaf"));
        stats.Set("Disposal_Leaf",0.f);
        auto* p=stats.Find("Disposal_Leaf");
        Check(p && !p->mValue && p->mType==STAT_TYPE_FLOAT);
        std::thread worker([p] { for (int i=0;i<2000;++i) p->Add(.25f); });
        for (int i=0;i<2000;++i) p->Add(.25f);
        worker.join();
        Check(StatFloat(*p)==1000.f);
    }
};
}
int main(int argc,char** argv) { return armytest::Run<armytest::Native>(argc,argv); }
