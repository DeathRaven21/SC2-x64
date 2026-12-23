#include "MultiplayerSummary.h"
#include "FrontendHosting.h"
#include "PostGameReport.h"
#include "SCGameSessionServices.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using Action=SummaryAction;
constexpr const char* commands[]{
    "QuitToMenu","ViewLeaderboard","SaveReplay","SwitchCategory","ChatSubmitSummaryPress",
    "SummaryAnalogHandler","SummaryButtonHandler","MPSummarySelectPlayer"
};
constexpr const char* tabsByName[]{"rb_summary","rb_units","rb_resources","rb_research"};
constexpr const char* rankNames[]{
    "left_ranked","right_ranked","left_previous_rank","left_current_rank",
    "disconnect_detected_label","disconnect_loss_label","right_previous_rank","right_current_rank"
};
void Show(ui::Element* e,bool state) { if (e) e->SetVisible(state); }
std::string Rank(float value) {
    // cvttss2si followed by unsigned decimal formatting.
    unsigned number=value>=-0x1p31f && value<0x1p31f?unsigned(int(value)):0x80000000u;
    return std::to_string(number);
}
} // namespace

void MultiplayerSummary::SetText(ui::Element* e,const std::string& value) {
    if (!e) return;
    if (host.setText) host.setText(*e,value);
    else e->style.text=value;
}

void MultiplayerSummary::SetVisible(bool state) {
    visible=state;
    if (host.services) host.services->summaryVisible=state;
}

bool MultiplayerSummary::Visible() const {
    return host.services?host.services->summaryVisible:visible;
}

void MultiplayerSummary::Initialize() {
    SetVisible(false);
    for (unsigned i=0;i<std::size(ui::PostGameReport::Keys);++i)
        categories[ui::PostGameReport::Keys[i]]=i<5?1:i<10?2:3;
    scene=host.load?host.load("mpsummary","frontend_summary_mp"):nullptr;
    if (host.services) host.services->summary=scene;
    if (!scene) return;
    host.transitions.SetVisible(*scene,false);
    if (host.bind)
        for (unsigned i=0;i<std::size(commands);++i) host.bind(commands[i],Action(i));
    for (unsigned i=0;i<tabs.size();++i) tabs[i]=scene->Find(tabsByName[i]);
    if (host.controller) {
        platform="360";
        limit=4;
        first=1;
        for (unsigned i=0;i<groups.size();++i)
            groups[i]=scene->Find(gpg::STR_Printf("g_player%u",i+1).c_str());
        for (unsigned i=0;i<selected.size();++i)
            selected[i]=scene->Find(gpg::STR_Printf("p%u_selected",i+1).c_str());
        prompt=scene->Find("a");
    } else {
        platform="pc";
        limit=8;
        first=6;
        Show(scene->Find("btn_leaderboards"),false);
        for (unsigned i=0;i<ranks.size();++i) ranks[i]=scene->Find(rankNames[i]);
    }
    if (host.raise) host.raise(host.replay);
}

void MultiplayerSummary::Shutdown() {
    SetVisible(false);
    if (!scene) return;
    scene=nullptr;
    if (host.services) host.services->summary=nullptr;
    if (host.unbind) {
        for (auto action:{Action::SwitchCategory,Action::QuitToMenu,Action::ViewLeaderboard,
                         Action::SaveReplay,Action::SubmitChat,Action::Analog,Action::Button,Action::SelectPlayer})
            host.unbind(commands[unsigned(action)]);
    }
    if (host.remove) host.remove("mpsummary");
    // The alias no longer owns these controls.
    tabs={};selected={};groups={};ranks={};prompt=previousFocus=nullptr;
}

void MultiplayerSummary::Rating() {
    SteamRatingReport result;
    bool available=host.rating && host.rating(result);
    Show(ranks[0],available);
    Show(ranks[1],available);
    if (!available) return;
    SetText(ranks[2],Rank(localWon?result.before:result.opponentBefore));
    SetText(ranks[3],Rank(localWon?result.after:result.opponentAfter));
    SetText(ranks[6],Rank(localWon?result.opponentBefore:result.before));
    SetText(ranks[7],Rank(localWon?result.opponentAfter:result.after));
    Show(ranks[4],false);
    Show(ranks[5],false);
    if (result.disconnected) {
        Show(ranks[4],true);
        SetText(ranks[7],"");
        if (!result.won) Show(ranks[5],true);
    }
}

void MultiplayerSummary::Update() {
    auto events=host.events;
    if (events && events->pending) {
        if (host.showSummary) host.showSummary();
        events->pending=false;
    }
    if (Visible() && !host.controller) Rating();
}
} // namespace Moho
