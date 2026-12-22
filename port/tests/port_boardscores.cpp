#include "LeaderboardScores.h"
#include "GSMGameData.h"
#include "GSMScoreServices.h"
#include "boardscores_fixture.h"
#include <string>

namespace boardscores {
using namespace Moho;
struct Native {
    LeaderboardService host;
    LeaderboardCatalog catalog{host};
    std::shared_ptr<LeaderboardScores> reports;
    GSMScoreServices hooks;
    GSMGameData game;
    int start=0;
    std::string current;
    explicit Native(Trial t) {
        host.bread=host.patch=true;
        host.name=[&](Id) { return current; };
        host.read=[&](Id,int,LeaderboardEntry& e) { e.score=start; };
        host.write=[](Id id,U mode,int value) {
            Write(reinterpret_cast<const char*>(std::uintptr_t(id)),mode,value);
        };
        catalog.RequestAll(t.Loaded());
        if (t.Loaded()) catalog.Add(catalog.tables[4],"Test Map",LeaderboardInfo("Uni",2,"Test Map"));
        for (auto& group:catalog.tables) {
            for (auto it=group.begin();it!=group.end();) {
                if (!std::strcmp(it->second->Name(),t.Omit())) it=group.erase(it);
                else ++it;
            }
            for (auto& row:group) {
                auto& h=*row.second;
                current=h.Name();
                if (!t.Ready() && current=="Patch_1.25") continue;
                start=t.Start(h.Name());
                h.Found(std::uintptr_t(h.Name()),true);
                h.Scores(1,1);
            }
        }
        LeaderboardScores::Services service;
        service.enabled=[t]{return t.Enabled();};
        service.rankedRating=[t](U index) {
            return t.PlayerStats()?t.Rating()+(index==178?59.f:0.f):0.f;
        };
        service.waitSeconds=[t]{return t.Wait();};
        service.log=Message;
        reports=std::make_shared<LeaderboardScores>(catalog,std::move(service));
        LeaderboardScores::Bind(hooks,reports);
        game.mUnknownD1=!t.Single();
        game.mUnknown1A5=t.Ranked();
        game.mUnknownC0=t.Rounds();
        game.mUnknown48=t.Map();
        game.mVictory=t.Victory();
        if (t.Options()) game.mOptions.insert("option");
        for (U j=0;j<t.Players();++j) {
            GSMPlayerData p;
            p.mUnknown10=t.PlayerId(j);
            p.mUnknown14=t.Army(j);
            p.mUnknown24=t.Team(j);
            p.mUnknown28=j;
            p.mUnknown29=t.Faction(j);
            p.mUnknown2A=t.Human(j);
            p.mUnknown2B=t.Observer(j);
            game.mPlayers.emplace(j,p);
        }
    }
    void Ready() { reports->CheckReady(); }
    void Submit(Trial t) {
        GSMPlayerScore s;
        s.totalScore=t.Sample(0);
        s.timePlayed=t.Sample(1);
        s.unitsBuilt=t.Sample(2);
        s.unitsKilled=t.Sample(3);
        s.massProduced=t.Sample(4);
        s.energyProduced=t.Sample(5);
        s.researchProduced=t.Sample(6);
        s.survived=t.Won();
        auto& local=game.mPlayers.find(t.Local())->second;
        if (t.i%2) hooks.leaderboard(local,game,s);
        else reports->Submit(local,game,s);
        if (t.i%13==4 && t.Loaded() && t.Ready()) reports->Ranked(s,t.Index());
        reports.reset();
        hooks.leaderboard(local,game,s);
    }
};
} // namespace boardscores
int main(int argc,char** argv) { return boardscores::Run<boardscores::Native>(argc,argv); }
