#include "stock_campaign_viewport.h"
#include "stock_family.h"

namespace {
using namespace stockcampaign;
enum class Route { Defense, Family, Lynch, Experimenter, Loss };
template<Route route>
void PlayFamily(CampaignViewport& play) {
    play.host.Script(R"lua(
        local uef=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF
        assert(uef.SC2_CA_U03.allPrimary and uef.SC2_CA_U04.allPrimary)
        assert(uef.SC2_CA_U01.allPrimary and uef.SC2_CA_U02.allPrimary)
        assert(not uef.SC2_CA_U05 or not uef.SC2_CA_U05.allPrimary)
        assert(not uef.SC2_CA_U06 or not uef.SC2_CA_U06.allPrimary)
    )lua");
    while (play.frames<1600 && (!play.firstObjective || !play.active)) play.Step();
    auto& list=play.view.objectives.items;
    std::printf("family opening ready %d dialogue %d objective %d active %d tick %d updates %d goals %zu\n",
                play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames,play.updates,list.size());
    Require(play.ready==stockfamily::level.ready && play.firstDialogue==62 && play.firstObjective==543 && play.active==543 &&
            play.updates && list.size()==1,"Factions or Family Plan startup");
    stockskirmish::Script(play.view.sim.mLua,"assert(type(LightFxStartSequence)=='function' and type(LightFxEnable)=='function')");
    stocktutorial::Orders actions{play.view,play.viewport,*play.Commander(),
        {},[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    stockfamily::Operation operation{actions};
    actions.step=[&] {
        play.Step();
        operation.Frame();
    };
    stocktutorial::Completion completion(play.host,operation.production);
    auto click=[&](ui::Scene& scene,const char* button) { ClickButton(play.host,scene,button); };
    operation.Base();
    if constexpr (route==Route::Loss) operation.Loss(completion,click);
    else operation.Opening(route==Route::Experimenter);
    if constexpr (route==Route::Family || route==Route::Lynch) {
        operation.Finish(completion,click,route==Route::Lynch);
    }
    Require(!play.host.prefs.HasFile(),"Factions or Family Plan private profile");
}
} // namespace

int main(int argc,char** argv) {
    PlayCampaign play=PlayFamily<Route::Defense>;
    if (argc==3 && std::string(argv[2])=="--full") play=PlayFamily<Route::Family>;
    else if (argc==3 && std::string(argv[2])=="--lynch-first") play=PlayFamily<Route::Lynch>;
    else if (argc==3 && std::string(argv[2])=="--experimenter") play=PlayFamily<Route::Experimenter>;
    else if (argc==3 && std::string(argv[2])=="--defeat") play=PlayFamily<Route::Loss>;
    else if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        int result=RunCampaignMap(argv[1],stockfamily::level,4,nullptr,play,73531u);
        if (!result) std::printf("stockfamily passed %s\n",stockfamily::level.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockfamily: %s\n",e.what());
        return 1;
    }
}
