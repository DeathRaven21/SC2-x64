#include "GSMGameData.h"
#include "GSMScoreServices.h"
#include "SteamMatchStats.h"
#include "SteamPlayerStats.h"
#include "steammatchstats_fixture.h"

namespace steammatchstats {
using namespace Moho;
static SteamProfileServices Provider(Trial t) {
    SteamProfileServices service;
    service.enabled=[t]{return t.Enabled();};
    service.readInteger=[](const char*,int&){return true;};
    service.readFloat=[](const char*,float&){return true;};
    service.writeInteger=[](const char*,int){++writes;return true;};
    service.writeFloat=[](const char*,float){++writes;return true;};
    service.updateAverage=[](const char*,float,double){++writes;return true;};
    service.store=[] {++stores;return true;};
    return service;
}
struct Native {
    GSMGameData game;
    std::shared_ptr<SteamPlayerStats> stats;
    std::shared_ptr<SteamMatchStats> output;
    GSMScoreServices host;
    explicit Native(Trial t):stats(std::make_shared<SteamPlayerStats>(Provider(t))) {
        game.mUnknown40=t.Id(0);
        game.mUnknownDD=t.Campaign();
        game.mUnknownD1=t.Network();
        game.mUnknown1A5=t.Ranked();
        game.mUnknown1B6=t.Disconnect();
        game.mUnknownC0=t.Rounds();
        game.mVictory=t.Victory();
        for (U j=0;j<t.Players();++j) {
            GSMPlayerData p;
            p.mUnknown0C=t.Rating(j);
            p.mUnknown10=t.Id(j);
            p.mUnknown14=j;
            p.mUnknown24=t.Team(j);
            p.mUnknown28=j;
            p.mUnknown29=t.Faction(j);
            p.mUnknown2A=t.Human(j);
            p.mUnknown2B=t.Observer(j);
            game.mPlayers.emplace(j,p);
        }
        if (t.Ready()) stats->OnReceived(0,1);
        t.Seed([&](U k,int value){stats->SetInteger(k,value);});
        output=std::make_shared<SteamMatchStats>(t.Owner()?stats:nullptr);
        SteamMatchStats::Bind(host,output);
    }
    ~Native() {
        output.reset();
        host.syncPlayer(game,{});
    }
    void Sync(Trial t,U pass) {
        GSMPlayerScore s;
        float* fields[]{
            &s.totalScore,&s.timePlayed,&s.unitsBuilt,&s.experimentalsBuilt,&s.unitsKilled,
            &s.enemiesKilled,&s.experimentalsDestroyed,&s.commandersDestroyed,&s.damageDealt,
            &s.damageReceived,&s.massProduced,&s.massConsumed,&s.massReclaimed,&s.energyProduced,
            &s.energyConsumed,&s.researchProduced,&s.researchIncome,&s.unitsUnlocked,
            &s.researchLearned,&s.experienceEarned
        };
        for (U k=0;k<20;++k) *fields[k]=t.Sample(k,pass);
        s.player=t.Id(t.Local());
        s.survived=t.Won(pass);
        if (pass==1) host.syncPlayer(game,s);
        else output->Sync(game,game.mPlayers.find(t.Local())->second,s);
        std::printf(" S%u",s.survived);
    }
    void ReportRating(U state) {
        SteamRatingReport r{1.5f,2,3,4,true,false};
        bool ok=output->Rating(state,r);
        Report(ok,Bits(r.before),Bits(r.after),Bits(r.opponentBefore),Bits(r.opponentAfter),
               r.won,r.disconnected);
    }
    void Dump() {
        U k=0;
        for (auto& e:stats->Entries()) Entry(k++,e.integer,Bits(e.number),Bits(e.count),Bits(e.seconds));
    }
};
} // namespace steammatchstats
int main(int argc,char** argv) { return steammatchstats::Run<steammatchstats::Native>(argc,argv); }
