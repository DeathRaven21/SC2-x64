#include "stock_world_input.h"
#include "../src/moho/ResearchPanel.h"
#include "../src/moho/ResearchTooltip.h"
#include "../src/moho/UnitBlueprint.h"

namespace stockresearch {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

void Play(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    s.Prepare("");
    ResearchPanel panel(s.L,s.orders);
    panel.Load();
    ResearchTooltip tips(s.L);
    tips.Load();
    Require(tips.Expand("Health <RB_ULB_HEALTH2,HealthMax,Percentage>%.")=="Health 15%.",
            "positive percentage tooltip");
    Require(tips.Expand("<RB_CBB_TRAINING01,HealthMax,Percentage>% and "
                        "<RB_CBB_TRAINING02,BuildCostMass,PercentageNegative>%.")=="10% and 3%.",
            "linked bonus tooltip");
    Require(tips.Expand("<RB_IAB_TRANSPORTCAPACITY,StoredUnitCapacity,>")=="10",
            "raw capacity tooltip");
    Require(panel.UsageCost("CBA_POWERDETONATE")==0 && panel.UsageCost("CCA_OVERCHARGE")==2000 &&
            panel.UsageCost("ULB_REGENERATION")==-1 && panel.UsageCost("missing")==-1,
            "incorrect ability energy");
    Require(panel.UnlockCategory("CAU_GUNSHIP")=="uca0103" &&
            panel.UnlockCategory("CLU_BOMBBOUNCER")=="BOMBBOUNCER" &&
            panel.UnlockCategory("ULB_REGENERATION").empty(),"missing build unlock");
    auto* gunship=panel.UnlockUnit("CAU_GUNSHIP");
    auto* kraken=panel.UnlockUnit("CSU_KRAKKEN");
    Require(gunship && gunship->mEconomy.mMassValue==75 && gunship->mEconomy.mEnergyValue==175 &&
            kraken && kraken->mEconomy.mBuildTime==190,"unlock blueprint mismatch");
    // BOMBBOUNCER describes both the construction gantry and the experimental.
    Require(!panel.UnlockUnit("CLU_BOMBBOUNCER") && !panel.UnlockUnit("ULB_REGENERATION"),
            "incorrect single-unit resolution");
    auto& grid=panel.Grid();
    Require(grid.unitWidth==56 && grid.unitHeight==56 && grid.elementWidth==56 &&
            grid.elementHeight==56 && grid.iconWidth==44 && grid.iconHeight==44,
            "wrong PC research grid");
    unsigned count=0,expanded=0,usage=0,unlocks=0;
    for (auto& [group,initial]:grid.initial) {
        auto nodes=panel.Nodes(group);
        Require(!nodes.empty(),"missing research group");
        bool found=false;
        for (auto& node:nodes) {
            ++count;
            usage+=panel.UsageCost(node.tech)>=0;
            unlocks+=panel.UnlockUnit(node.tech)!=nullptr;
            if (node.info.find("<RB_")!=std::string::npos) {
                auto description=tips.Expand(node.info);
                Require(description.find("<RB_")==std::string::npos,"unresolved research tooltip");
                ++expanded;
            }
            found|=node.tech==initial;
            Require(!node.label.empty() && node.column>=1 && node.row>=1 && !node.icon.empty(),
                    "missing PC research cell");
            Require(!grid.images.at(node.ImageKey()).empty(),"missing PC research frame");
        }
        Require(found,"missing initial selection");
    }
    std::printf("research tooltips %u resolved usage %u unlocks %u\n",expanded,usage,unlocks);
    auto* army=s.orders.player->Army(0);
    auto first=panel.Id("ULB_REGENERATION");
    auto second=panel.Id("ULB_RADAR");
    std::printf("research groups %zu nodes %u points %d first %u second %u\n",
                grid.initial.size(),count,panel.Available(),first,second);
    Require(army && panel.Unlocked(first) && !panel.Unlocked(second),"initial tree state");
    Require(!panel.TryResearch(second),"accepted locked research");
    Require(panel.Cost(first)==2 && panel.Cost(second)==1,"unexpected base costs");
    Require(panel.Available()>=3,"insufficient initial research points");
    auto before=panel.Available();
    Require(panel.TryResearch(first) && !panel.TryResearch(first),"duplicate research");
    Require(panel.Unlocked(second) && panel.TryResearch("ULB_RADAR"),"predicted prerequisite");
    Require(panel.Available()==before-3,"lost predicted cost");
    Script(s.L,R"lua(
        assert(IsResearchInProgress() and GetResearchCosts()==3)
        assert(GetResearchLevel(GetResearchId('ULB_RADAR'))==1)
        assert(not IsCompletedResearch(GetResearchId('ULB_RADAR')))
    )lua");
    auto& real=*sim.mArmies.at(0);
    int finished=0;
    while (sim.mTick<80) {
        client.Advance();
        panel.Refresh();
        if (!finished && !army->mResearchSpent && army->FindResearch(second)->completed) finished=sim.mTick;
    }
    Script(s.L,R"lua(
        for _,tech in ipairs({'ULB_REGENERATION','ULB_RADAR'}) do
            local id=GetResearchId(tech)
            assert(GetResearchLevel(id)==1 and IsCompletedResearch(id))
            assert(GetCompletedResearchTotal(id)==1)
        end
        assert(not IsResearchInProgress() and GetResearchCosts()==0)
    )lua");
    Require(finished && real.ResearchFlag(first,2) && real.ResearchFlag(second,2) &&
            army->mResearchQueue.Commands().empty(),"research did not retire");
    Require(panel.Unlocked(panel.Id("ULB_VISION")),"unlocked path missing");
    Require(!lua_gettop(s.L),"player query stack not balanced");
    std::printf("completed ULB_REGENERATION ULB_RADAR tick %d remaining %d\n",finished,panel.Available());
}
} // namespace stockresearch

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        return stockskirmish::Run(false,stockresearch::Play);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock research check failed at %s\n",e.what());
        return 1;
    }
}
