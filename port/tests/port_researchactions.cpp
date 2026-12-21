#include "research_panel_native.h"
#include "researchactions_fixture.h"
#include "../src/moho/ResearchActions.h"

namespace researchactions {
struct Player : Native {
    Console console;
    ResearchActions actions{ui.Get(),panel,&console};
    explicit Player(const Plan& plan):Native(plan) {
        auto* command=console.Find("ToggleResearchMenu");
        if (!command) std::abort();
        if (plan.index==0) std::printf("%s %s ",command->Name(),command->Help());
        actions.sound=[](const std::string& cue) { Sound(cue.c_str()); };
    }
    void State() { Show(actions.Open()); Show(actions.Locked()); }
    void Gates(bool ready,bool hud,bool blocked) {
        actions.windowReady=ready; actions.hudBlocked=hud; actions.viewBlocked=blocked;
    }
    void Lock(bool value) { actions.SetLocked(value); State(); }
    void Tab() { console.Execute("ToggleResearchMenu"); State(); }
    void Hud(U event) { Show(actions.HudOpenResearch(event)); State(); }
    void Close(U event) { Show(actions.CloseResearchMenu(event)); State(); }
    void Buy(U event,U i) { Show(actions.AttemptResearch(event,names[i])); }
    void Cells() {
        auto entries=panel.Nodes("UEF_LAND");
        auto& images=panel.Grid().images;
        for (auto name:names) {
            for (auto& entry:entries) if (entry.tech==name) {
                Show(unsigned(entry.state)+1);
                Show(entry.state!=ResearchPanel::State::Disabled);
                std::printf("%s/%s ",images.at(entry.ImageKey()).c_str(),images.at(entry.ImageKey(true)).c_str());
            }
        }
    }
};
} // namespace researchactions

int main(int argc,char** argv) { return researchactions::Execute<researchactions::Player>(argc,argv); }
