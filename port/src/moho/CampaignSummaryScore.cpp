#include "CampaignSummary.h"
#include "CampaignGameData.h"
#include "Localization.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "UISceneMovie.h"
#include "UserFrame.h"
#include "UserOptions.h"
#include "gpg/Str.h"
#include <cmath>

namespace Moho {
namespace {
std::string String(const LuaObject& value) {
    if (!value.Push()) return {};
    const char* text=LuaArgument(value.State(),-1).ToString();
    std::string result=text?text:"";
    LuaPop(value.State(),1);
    return result;
}

int Integer(const LuaObject& table,const char* key) {
    auto value=LuaRawField(table,key);
    if (!value.State()) return 0;
    int result=value.PushArgument().ToInteger();
    LuaPop(value.State(),1);
    return result;
}

bool Success(const LuaObject& record) {
    auto flag=LuaRawField(record,"success");
    if (!flag.State()) return false;
    bool success=flag.PushArgument().ToBoolean();
    LuaPop(flag.State(),1);
    return success;
}

std::string Elapsed(const UIClock& clock,const std::string& prefix) {
    // Only hours and minutes are truncated. The formatter rounds the
    // remaining seconds without carrying a displayed 60 into minutes.
    long double time=clock.tick?*clock.tick:0;
    if (clock.fraction) time+=*clock.fraction;
    time*=.1f;
    const float hours=float(std::trunc(time*(1./3600.)));
    const float whole=hours*3600.f;
    const float minutes=float(std::trunc((time-whole)*(1./60.)));
    double seconds=double(time-(whole+static_cast<long double>(minutes)*60.f));
    return gpg::STR_Printf("%s%02.0f:%02.0f:%02.0f",prefix.c_str(),double(hours),double(minutes),seconds);
}
} // namespace

void CampaignSummaryHost::Attach(const UserFrameReceiver& frame) {
    clock=frame.Clock();
    focusArmy=[&frame] { return frame.Player().Army(frame.FocusArmy()); };
}

void CampaignSummary::Refresh() {
    if (!scene || !host.lua) return;
    auto info=Field("/lua/ui/campaign/campaign_info.lua","CampaignInfo");
    const char* layout=pad?"gamepad":"pc";
    const char* faction="";
    LuaObject artwork;
    if (auto* army=host.focusArmy?host.focusArmy():nullptr) {
        switch (army->mVariable.mFaction) {
        case 0:faction="UEF";break;
        case 1:faction="Cybran";break;
        case 2:faction="Illuminate";break;
        }
        artwork=LuaRawField(LuaRawField(info,faction),layout);
        // Tutorial history uses its own key, after the army chose the artwork.
        if (operation.find("_TUT_")!=std::string::npos) faction="Tutorial";
    }
    if (auto* item=scene->Find("faction_movie")) {
        auto movie=String(LuaRawField(artwork,"movie"));
        if (auto* player=host.movie?host.movie(*item):nullptr) {
            player->Open(movie.c_str(),true,true);
            player->Play();
        } else item->style.text=movie;
    }

    auto profile=CurrentUserProfile(host.lua);
    auto progress=LuaRawField(LuaRawField(profile,"campaign"),faction);
    auto current=LuaRawField(progress,operation.c_str());
    auto score=LuaRawField(LuaRawIndex(current,difficulty),"ScoreSummary");
    if (!score.State() || LuaIsNil(score)) return;
    bool success=Success(current);
    if (auto* completed=scene->Find("op_completed")) completed->SetVisible(success);
    if (auto* failed=scene->Find("op_failed")) failed->SetVisible(!success);
    auto label=[](ui::Element& item,const std::string& text) {
        item.style.text=text;
        item.style.localize=false;
    };
    auto path=gpg::STR_Printf("/maps/%s/%s_OpStrings.lua",operation.c_str(),operation.c_str());
    auto name=Field(path.c_str(),"OPERATION_NAME");
    if (auto* title=scene->Find("label_title");title && name.State()) {
        auto localized=LOC(host.lua,String(name).c_str());
        label(*title,Text("title_prefix")+localized);
    }
    if (auto* level=scene->Find("label_difficulty")) {
        constexpr const char* names[]{"easy","medium","hard"};
        std::string value;
        if (difficulty>=1 && difficulty<=3) value=Text(names[difficulty-1],"difficulty");
        label(*level,Text("difficulty_title","difficulty")+value);
    }
    if (auto* timer=scene->Find("label_time"))
        label(*timer,Elapsed(host.clock,Text("elapsed_time_prefix")));

    auto image=[&](ui::Element& item,const LuaObject& table,const char* field) {
        auto path=String(LuaRawField(table,field));
        item.style.image.SetTexture(item,host.device,path.c_str(),host.textures);
    };
    const auto medals=LuaRawField(LuaRawField(info,"medals"),layout);
    auto rating=[&](const char* metric,const char* control,const char* earned,const char* empty) {
        int count=Integer(score,metric);
        for (int i=1;i<=5;++i)
            if (auto* item=scene->Find(gpg::STR_Printf(control,i).c_str()))
                image(*item,medals,i<=count?earned:empty);
    };
    rating("OverallMedals","rank_overall_%d",gpg::STR_Printf("difficulty_%d",difficulty).c_str(),"off");
    rating("TimeStars","rating_time_%d","star_on","star_off");
    rating("CombatStars","rating_combat_%d","star_on","star_off");
    rating("ResearchStars","rating_research_%d","star_on","star_off");
    rating("ObjectivesStars","rating_obj_%d","star_on","star_off");
    if (auto* points=scene->Find("label_score"))
        label(*points,gpg::STR_Printf("%d",Integer(score,"OverallPoints")));
    if (!pad) if (auto* logo=scene->Find("logo_faction")) image(*logo,artwork,"faction_logo");
    if (host.refreshObjectives) host.refreshObjectives();
    else RenderObjectives();
    // The PC reads the score again if a session exists. No publication follows.
    if (host.mission && campaign::Current(*host.mission)) {
        campaign::Current(*host.mission);
        Integer(score,"OverallPoints");
    }
}
} // namespace Moho
