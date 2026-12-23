#include "stock_campaign_viewport.h"
#include "stock_strike.h"

namespace {
using namespace stockcampaign;
template<bool Full>
void PlayStrike(CampaignViewport& play) {
    play.host.Script(R"lua(
        local uef=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF
        assert(uef.SC2_CA_U01.allPrimary and uef.SC2_CA_U02.allPrimary)
        assert(not uef.SC2_CA_U03 or not uef.SC2_CA_U03.allPrimary)
        assert(not uef.SC2_CA_U04 or not uef.SC2_CA_U04.allPrimary)
    )lua");
    while (play.frames<1600 && (!play.firstObjective || !play.active)) play.Step();
    auto& list=play.view.objectives.items;
    std::printf("strike opening ready %d dialogue %d objective %d active %d tick %d updates %d goals %zu\n",
                play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames,play.updates,list.size());
    Require(play.ready==1 && play.firstDialogue==53 && play.firstObjective==294 && play.active==294 &&
            play.updates && list.size()==1,"Strike While Cold startup");
    stocktutorial::Orders actions{play.view,play.viewport,*play.Commander(),
        [&] { play.Step(); },[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    stockstrike::Operation operation{actions};
    operation.Opening();
    operation.Islands();
    if constexpr (Full) {
        operation.Finish(play.host,[&](ui::Scene& scene,const char* button) {
            ClickButton(play.host,scene,button);
        });
    }
    Require(!play.host.prefs.HasFile(),"Strike While Cold private profile");
}
} // namespace

int main(int argc,char** argv) {
    const bool full=argc==3 && std::string(argv[2])=="--full";
    if (argc!=2 && !full) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        int result=RunCampaignMap(argv[1],stockstrike::level,2,nullptr,
                                  full?PlayStrike<true>:PlayStrike<false>,73531u);
        if (!result) std::printf("stockstrike passed %s\n",stockstrike::level.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockstrike: %s\n",e.what());
        return 1;
    }
}
