#include "stock_campaign_viewport.h"
#include "stock_offbase.h"

namespace {
using namespace stockcampaign;
template<bool Full>
void PlayOffBase(CampaignViewport& play) {
    while (play.frames<1600 && (!play.firstObjective || !play.active)) play.Step();
    auto& list=play.view.objectives.items;
    std::printf("off base opening ready %d dialogue %d objective %d active %d tick %d updates %d goals %zu\n",
                play.ready,play.firstDialogue,play.firstObjective,play.active,play.frames,play.updates,list.size());
    Require(play.ready==1 && play.firstDialogue==43 && play.firstObjective==449 &&
            play.active==449 && play.updates && list.size()==2,"Off Base startup");
    stocktutorial::Orders actions{play.view,play.viewport,*play.Commander(),
        [&] { play.Step(); },[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    stockoffbase::Operation operation{actions};
    operation.Opening();
    operation.Charlie();
    operation.SecondPhase();
    if constexpr (Full) {
        stockoffbase::Finale finale{operation};
        finale.Play(play.host,[&](ui::Scene& scene,const char* button) { ClickButton(play.host,scene,button); });
    }
    Require(!play.host.prefs.HasFile(),"Off Base private profile");
}
} // namespace

int main(int argc,char** argv) {
    const bool full=argc==3 && std::string(argv[2])=="--full";
    if (argc!=2 && !full) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        int result=RunCampaignMap(argv[1],stockoffbase::level,1,nullptr,
                                  full?PlayOffBase<true>:PlayOffBase<false>,73531u);
        if (!result) std::printf("stockoffbase passed %s\n",stockoffbase::level.id);
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockoffbase: %s\n",e.what());
        return 1;
    }
}
