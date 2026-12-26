#include "stock_campaign_viewport.h"
#include "stock_alliance.h"
#include "stock_team_save.h"

namespace {
using namespace stockcampaign;
enum class Route { Rescue, Win, Loss, Launch, Bridge, TraceBridge };
template<Route route>
void PlayAlliance(CampaignViewport& play) {
    play.host.Script(R"lua(
        local campaign=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
        local uef=campaign.UEF
        assert(uef.SC2_CA_U01.allPrimary and uef.SC2_CA_U02.allPrimary and uef.SC2_CA_U03.allPrimary)
        assert(uef.SC2_CA_U04.allPrimary and uef.SC2_CA_U05.allPrimary)
        assert(not uef.SC2_CA_U06 or not uef.SC2_CA_U06.allPrimary)
        assert(not campaign.Illuminate or not campaign.Illuminate.SC2_CA_I01 or not campaign.Illuminate.SC2_CA_I01.allPrimary)
    )lua");
    Require(play.host.catalog.completed.count("SC2_CA_U06") && !play.host.catalog.completed.count("SC2_CA_I01") &&
            !play.host.catalog.completed.count("SC2_CA_C01"),"alliance faction prerequisite");
    auto step=[&] {
        play.Step();
        if constexpr (route==Route::TraceBridge) {
            // Include all unit positions, velocities, health, order targets
            // and the simulation random stream on every published tick.
            using Check=stockplay::TeamSaveCheck;
            auto& sim=play.view.sim;
            auto state=Check::Snapshot(sim);
            std::printf("BRIDGE %d %s\n",sim.mTick,Check::Digest(state).c_str());
        }
    };
    while (play.frames<1600 && (!play.firstObjective || !play.active)) step();
    auto& list=play.view.objectives.items;
    std::printf("alliance opening ready %d dialogue %d objective %d active %d tick %d updates %d goals %zu\n",
                play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames,play.updates,list.size());
    Require(play.ready==stockalliance::level.ready && play.firstDialogue==23 &&
            play.firstObjective==490 && play.active==490 && play.updates && list.size()==1,
            "End of an Alliance startup");
    stocktutorial::Orders actions{play.view,play.viewport,*play.Commander(),
        step,[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    stockalliance::Operation operation{actions};
    stocktutorial::Completion completion(play.host,operation.production);
    auto click=[&](ui::Scene& scene,const char* button) { ClickButton(play.host,scene,button); };
    operation.Opening(play.host,click);
    if constexpr (route==Route::Loss) operation.Loss(completion,click);
    if constexpr (route==Route::Launch) operation.Launch();
    constexpr bool bridge=route==Route::Bridge || route==Route::TraceBridge;
    if constexpr (route==Route::Win || bridge) operation.Finish(completion,click,bridge);
    Require(!play.host.prefs.HasFile(),"End of an Alliance private profile");
}
} // namespace

int main(int argc,char** argv) {
    PlayCampaign play=PlayAlliance<Route::Rescue>;
    if (argc==3 && std::string(argv[2])=="--full") play=PlayAlliance<Route::Win>;
    else if (argc==3 && std::string(argv[2])=="--defeat") play=PlayAlliance<Route::Loss>;
    else if (argc==3 && std::string(argv[2])=="--nuke") play=PlayAlliance<Route::Launch>;
    else if (argc==3 && std::string(argv[2])=="--bridge") play=PlayAlliance<Route::Bridge>;
    else if (argc==3 && std::string(argv[2])=="--trace-bridge") play=PlayAlliance<Route::TraceBridge>;
    else if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        int result=RunCampaignMap(argv[1],stockalliance::level,5,nullptr,play,73531u);
        if (!result) std::printf("stockalliance passed %s\n",stockalliance::level.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockalliance: %s\n",e.what());
        return 1;
    }
}
