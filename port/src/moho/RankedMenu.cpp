#include "RankedMenu.h"
#include "UserPrefs.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using Action=RankedAction;
struct Binding { const char* key; Action action; };
constexpr Binding callbacks[]{
    {"RequestFindGame",Action::Request},
    {"CancelFindGame",Action::Cancel},
    {"CancelFindMatch",Action::CancelMatch},
    {"MatchSelectFactionUEF",Action::UEF},
    {"MatchSelectFactionCyb",Action::Cybran},
    {"MatchSelectFactionIll",Action::Illuminate},
    {"MatchSelectFactionRandom",Action::Random},
    {"AssMatchSelect",Action::Assassination},
    {"SupMatchSelect",Action::Supremacy},
    {"MatchRanked",Action::Ranked},
    {"MatchUnranked",Action::Unranked},
    {"RankedEnableChallenge",Action::Challenge},
    {"RatingRangeIncrease",Action::Increase},
    {"RatingRangeDecrease",Action::Decrease}
};
std::string ChallengeKey(const CUserPrefs& store) {
    return gpg::STR_Printf("profile.profiles[%d].EnableChallenge",store.ReadInt("profile.current",0));
}
} // namespace

void RankedMenu::Initialize() {
    if (!host.controller) {
        menu=host.load("ranked","frontend_ranked");
        if (!menu) return;
        host.transitions.SetVisible(*menu,false);
        find=menu->Find("b_find");
        cancel=menu->Find("b_cancel");
        modes=menu->Find("rg_mode");
        factions=menu->Find("rg_faction");
        tabs=menu->Find("rg_tabs");
        cancelFind=menu->Find("b_cancel_find");
        search=menu->Find("searching_dialog");
        options=menu->Find("g_options");
        message=menu->Find("match_message");
        ranked=menu->Find("tab_ranked");
        assassination=menu->Find("rb_mode_asn");
        supremacy=menu->Find("rb_mode_sup");
        rankedText=menu->Find("label_ranked");
        unrankedText=menu->Find("label_unranked");
        challengeGroup=menu->Find("g_challenge_toggle");
        challengeButton=menu->Find("challenge_checkbox");
        mark=menu->Find("challenge_check");
        range=menu->Find("g_rating_range");
        player=menu->Find("player_name_label");
        avatar=menu->Find("player_avatar");
        rating=menu->Find("player_rating");
        low=menu->Find("min_rating_val");
        high=menu->Find("max_rating_val");
        if (!initialized) {
            for (const auto& entry:callbacks) host.bind(entry.key,entry.action);
            if (host.frameUpdates) host.frameUpdates(true);
        }
    }
    initialized=true;
}

void RankedMenu::Shutdown() {
    if (!host.controller) {
        for (auto& entry:callbacks) {
            // Both mode keys include a trailing space only during removal.
            if (entry.action==Action::Assassination) host.unbind("AssMatchSelect ");
            else if (entry.action==Action::Supremacy) host.unbind("SupMatchSelect ");
            else host.unbind(entry.key);
        }
        if (host.frameUpdates) host.frameUpdates(false);
        host.remove("ranked");
        menu=nullptr;
        active=false;
    }
    initialized=false;
}

void RankedMenu::Activate(bool show) {
    pending=false;
    if (!initialized) Initialize();
    if (host.controller || !menu) return;
    active=show;
    if (auto* store=host.preferences) {
        auto key=ChallengeKey(*store);
        if (show) challenge=store->ReadInt(key,1)==1;
        else store->WriteInt(key,challenge?1:0);
    }
    if (show) {
        tab=mode=faction=0;
        if (tabs) host.radio.Reset(*tabs);
        if (ranked) host.radio.Select(*ranked,true);
    }
    host.transitions.SetVisible(*menu,show);
    Enable(find,false);
    Reset();
}

void RankedMenu::Enable(ui::Element* e,bool enabled) {
    if (!e) return;
    e->enabled=enabled;
    if (host.refresh) host.refresh(*e);
}
void RankedMenu::EnableGroups(bool enabled) {
    for (auto* group:{modes,factions,tabs}) if (group) host.radio.Enable(*group,enabled);
}

void RankedMenu::Reset() {
    mode=faction=0;
    if (!menu) return;
    if (search) search->SetVisible(false);
    if (cancelFind) cancelFind->SetVisible(false);
    if (range) range->SetVisible(false);
    Enable(cancel,true);
    EnableGroups(true);
    if (options) options->SetVisible(true);
    if (modes) host.radio.Reset(*modes);
    if (factions) host.radio.Reset(*factions);
    if (tab==0) {
        if (rankedText) rankedText->style.color=0xffffffff;
        if (unrankedText) unrankedText->style.color=0xaaaaaaaa;
        if (assassination) host.radio.Select(*assassination,true);
        if (supremacy) supremacy->SetVisible(false);
        mode=1;
        if (challengeGroup) challengeGroup->SetVisible(true);
        if (challengeButton) challengeButton->enabled=true;
        if (mark) mark->SetVisible(challenge);
    } else {
        if (challengeGroup) challengeGroup->SetVisible(false);
        if (supremacy) supremacy->SetVisible(true);
        if (rankedText) rankedText->style.color=0xaaaaaaaa;
        if (unrankedText) unrankedText->style.color=0xffffffff;
    }
}

bool RankedMenu::Dispatch(Action action,ui::Element& source,const MauiEvent& event) {
    const bool click=event.keyCode==1;
    const bool available=click && source.enabled;
    switch (action) {
    case Action::Request:                                                      // 0xc5ca30
        if (click && host.catalogReady) return Request();
        break;
    case Action::Cancel:                                                       // 0xc5df70
        if (click) {
            Activate(false);
            if (host.mainMenu) host.mainMenu(true);
        }
        break;
    case Action::CancelMatch:                                                  // 0xc5dff0
        if (click) {
            if (host.cancelMatch) host.cancelMatch();
            Reset();
        }
        break;
    case Action::UEF:case Action::Cybran:case Action::Illuminate:case Action::Random:
        if (available) {                                                       // 0xc5cc10..0xc5cdf0
            faction=int(action)-int(Action::UEF)+1;
            Enable(find,mode!=0);
        }
        break;
    case Action::Assassination:case Action::Supremacy:                          // 0xc5ce90,0xc5cf30
        if (available) {
            mode=action==Action::Assassination?1:2;
            Enable(find,faction!=0);
        }
        break;
    case Action::Ranked:case Action::Unranked:                                  // 0xc5d190,0xc5d220
        if (source.enabled) {
            tab=action==Action::Unranked?1:0;
            Reset();
            Enable(find,false);
        }
        break;
    case Action::Challenge:                                                   // 0xc5cfd0
        if (available) {
            challenge=!challenge;
            if (mark) mark->SetVisible(challenge);
        }
        break;
    case Action::Increase:case Action::Decrease:                               // 0xc5d070,0xc5d100
        if (available && host.adjustRange) host.adjustRange(action==Action::Increase);
        break;
    }
    return true;
}
} // namespace Moho
