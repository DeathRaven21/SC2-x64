#include "stock_campaign_viewport.h"
#include "stock_titans.h"

namespace {
using namespace stockcampaign;
enum class Route { Opening, Capture, Conquer };
template<Route route>
void PlayTitans(CampaignViewport& play) {
    play.host.Script(R"lua(
        local uef=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF
        assert(uef.SC2_CA_U03.allPrimary)
        assert(uef.SC2_CA_U01.allPrimary and uef.SC2_CA_U02.allPrimary)
        assert(not uef.SC2_CA_U04 or not uef.SC2_CA_U04.allPrimary)
        assert(not uef.SC2_CA_U05 or not uef.SC2_CA_U05.allPrimary)
    )lua");
    while (play.frames<1600 && (!play.firstObjective || !play.active)) play.Step();
    auto& list=play.view.objectives.items;
    std::printf("titans opening ready %d dialogue %d objective %d active %d tick %d updates %d goals %zu\n",
                play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames,play.updates,list.size());
    Require(play.ready==stocktitans::level.ready && play.firstDialogue==43 && play.firstObjective==1070 && play.active==1070 &&
            play.updates && list.size()==2,"Titans of Industry intro");
    stocktutorial::Orders actions{play.view,play.viewport,*play.Commander(),
        [&] { play.Step(); },[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    stocktitans::Operation operation{actions};
    constexpr bool capture=route!=Route::Conquer;
    operation.Opening();
    if constexpr (capture) operation.Bravo();
    if constexpr (route!=Route::Opening) {
        operation.Finish(play.host,[&](ui::Scene& scene,const char* button) {
            ClickButton(play.host,scene,button);
        },capture);
    }
    Require(!play.host.prefs.HasFile(),"Titans of Industry private profile");
}
} // namespace

int main(int argc,char** argv) {
    PlayCampaign play=PlayTitans<Route::Opening>;
    if (argc==3 && std::string(argv[2])=="--full") play=PlayTitans<Route::Capture>;
    else if (argc==3 && std::string(argv[2])=="--brutal") play=PlayTitans<Route::Conquer>;
    else if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        int result=RunCampaignMap(argv[1],stocktitans::level,3,nullptr,play,73531u);
        if (!result) std::printf("stocktitans passed %s\n",stocktitans::level.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stocktitans: %s\n",e.what());
        return 1;
    }
}
