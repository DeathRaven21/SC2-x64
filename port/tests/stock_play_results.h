#pragma once
#include "stock_play_frontend.h"
#include "stock_play_files.h"
#include "../src/moho/CampaignSummary.h"
#include "../src/moho/FrontEndData.h"
#include "../src/moho/UIDialogLua.h"

namespace stockplay {
// The summary uses the front end for its scene and localization. Combat
// data, mission goals, the active army and the clock come from this match.
struct CampaignResults {
    stockworld::Session& s;
    stockfrontend::Context& ctx;
    SessionExit exit{s.phase};
    CampaignSummaryHost host;
    CampaignSummary summary{host};
    std::unique_ptr<ui::SceneMovie> clip;
    std::string next;
    bool paused=false;
    CampaignResults(stockworld::Session& session,stockfrontend::Context& context):s(session),ctx(context) {}

    void Bind(UIDialogLua& feedback,WindowMovie& video,ui::ScenePainter& painter) {
        s.phase.canRestart=true;
        host.Attach(ctx.ui);
        host.Attach(s.receiver);
        host.lua=ctx.L;
        host.prefs=&ctx.prefs;
        host.phase=&s.phase;
        host.exit=&exit;
        host.scenario=&s.scenario;
        host.objectives=&s.objectives;
        host.beforeShow=[this,&painter] {
            Require(summary.Initialize(),"Campaign result scene");
            PrepareLayers(*summary.scene,painter,ctx.L);
        };
        host.pause=[this] { paused=true; };
        host.movie=[this,&video](ui::Element& e) {
            if (!clip) clip=std::make_unique<ui::SceneMovie>(e,&video.player);
            return clip.get();
        };
        // Queue the transition until the current map and local client
        // have released their scene and simulation data.
        host.launch=[this](const std::string& operation) { next=operation; };
        feedback.campaignSummary=[this] { summary.Show(); };
        feedback.restartGame=[this] { s.phase.RequestRestart(); };
        feedback.exitGame=[this] { exit.Request(7,false); };
        summary.Register(s.L);
        ctx.Script("FrontEndData=FrontEndData or {}");
        RegisterFrontEndData(s.L,ctx.L);
        stockskirmish::Script(s.L,R"lua(
            function UISetLockInput(value) playerSync.locked=value end
            local campaign=import('/lua/ui/campaign/campaignmanager.lua')
            local prefs=import('/lua/user/prefs.lua')
            local submit=campaign.OperationVictory
            function campaign.OperationVictory(result,skip)
                -- The stock script compares the old high score before
                -- assigning this result. A first visit has no previous run.
                local id,key,difficulty=result.campaignID,result.opKey,result.difficulty
                local progress=prefs.GetFromCurrentProfile('campaign') or {}
                if id and key and difficulty then
                    progress[id]=progress[id] or {}
                    local entry=progress[id][key] or {{},{},{}}
                    progress[id][key]=entry
                    entry[difficulty]=entry[difficulty] or {}
                    if not entry[difficulty].ScoreSummary then
                        entry[difficulty].ScoreSummary={OverallPoints=0}
                        prefs.SetToCurrentProfile('campaign',progress)
                    end
                end
                submit(result,skip)
                playerSync.operation=result
            end
        )lua");
    }
    bool Change(SessionChange& change) const {
        if (!next.empty()) change={SessionChange::Kind::Campaign,next,summary.difficulty,summary.noNis};
        else if (exit.Pending()) change={SessionChange::Kind::Lobby,{}};
        else if (s.phase.phase==12) change={SessionChange::Kind::Restart,{}};
        return bool(change);
    }
    void Shutdown() {
        clip.reset();
        summary.Shutdown();
    }
};
} // namespace stockplay
