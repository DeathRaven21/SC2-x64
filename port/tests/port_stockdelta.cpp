#include "stock_campaign_viewport.h"
#include "stock_delta.h"

namespace {
using namespace stockcampaign;

void SelectDelta(LaunchHost& host) {
    // Carry only the completed UEF campaign into the private profile.
    host.Script(R"lua(
        local sequence=import('/lua/ui/campaign/campaignmanager.lua').campaignSequence
        local uef={}
        for _,op in ipairs(sequence.UEF) do uef[op]={allPrimary=true} end
        assert(table.getsize(uef)==6 and uef.SC2_CA_U06.allPrimary)
        import('/lua/user/prefs.lua').SetToCurrentProfile('campaign',{UEF=uef})
    )lua");
    auto& catalog=host.catalog;
    catalog.Initialize();
    catalog.Activate(true);
    Require(catalog.operationsPerFaction==6 && catalog.menu && catalog.menu->visible,"delta campaign catalog");
    auto* illuminate=catalog.menu->Find("campaign_illuminate");
    auto* cybran=catalog.menu->Find("campaign_cybran");
    Require(illuminate && illuminate->enabled && cybran && !cybran->enabled && catalog.completed.count("SC2_CA_I01") &&
            !catalog.completed.count("SC2_CA_I02") && !catalog.completed.count("SC2_CA_C01"),"delta faction prerequisite");
    host.Click(*catalog.menu,"SelectFaction","Illuminate");
    Require(catalog.operation=="SC2_CA_I01" && !catalog.skipNIS,"delta operation");
    host.Click(*catalog.menu,"StartSelectedCampaignOp");
}

template<bool full,bool defeat>
void PlayDelta(CampaignViewport& play) {
    play.host.Script(R"lua(
        local c=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
        assert(c.UEF.SC2_CA_U06.allPrimary and not c.Illuminate and not c.Cybran)
    )lua");
    while (play.frames<1600 && (!play.firstObjective || !play.active)) play.Step();
    auto& list=play.view.objectives.items;
    std::printf("delta opening ready %d dialogue %d objective %d active %d tick %d updates %d goals %zu\n",
                play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames,play.updates,list.size());
    Require(play.ready==play.mission.ready && play.active && play.firstObjective && play.updates && list.size()==1,
            "Delta Force startup");
    stocktutorial::Orders actions{play.view,play.viewport,*play.Commander(),
        [&] { play.Step(); },[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    stockdelta::Operation operation{actions};
    stocktutorial::Completion completion(play.host,operation.production);
    auto click=[&](ui::Scene& scene,const char* button) { ClickButton(play.host,scene,button); };
    operation.Opening();
    if constexpr (defeat) operation.Defeat(completion,click);
    else {
        operation.openingTick=play.firstObjective;
        actions.step=[&] { play.Step(); operation.Observe(); };
        operation.Defend(full,completion,click);
    }
    Require(!play.host.prefs.HasFile(),"Delta Force private profile");
}
} // namespace

int main(int argc,char** argv) {
    PlayCampaign play=PlayDelta<false,false>;
    if (argc==3 && std::string(argv[2])=="--defeat") play=PlayDelta<false,true>;
    else if (argc==3 && std::string(argv[2])=="--full") play=PlayDelta<true,false>;
    else if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        auto& mission=Lookup("SC2_CA_I01");
        int result=RunCampaignMap(argv[1],mission,0,SelectDelta,play,73531u);
        if (!result) std::printf("stockdelta passed %s\n",mission.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockdelta: %s\n",e.what());
        return 1;
    }
}
