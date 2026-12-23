#include "mpdata_fixture.h"
#include "scgame_local_driver.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/SCGameSessionServices.h"

namespace mpdata {
using namespace Moho;
struct Native : scgamedisconnect::LocalDriver {
    Trial t;
    MultiplayerSummaryHost host;
    SCGameSessionServices services;
    MultiplayerSummary summary{host};
    std::shared_ptr<GameSessionManager> manager;
    UserArmy roster[count];
    explicit Native(Trial state):t(state) {
        GSMGameData game;
        for (U j=0;j<count;++j) {
            if (t.Seed(j)) summary.byArmy[int(j)].score=t.Score(j);
            if (!t.Exists(j)) continue;
            GSMPlayerData data;
            data.mUnknown28=static_cast<unsigned char>(j);
            data.mUnknown10=t.Player(j);
            data.mUnknown24=t.Team(j);
            game.mPlayers.emplace(j,data);
        }
        manager=GameSessionManager::Create(game,0);
        host.services=&services;
        host.session=manager.get();
        host.controller=t.Pad();
        host.rating=[](SteamRatingReport&) { return Rating(); };
    }
    void Refresh(U pass) {
        auto& list=world->Player().armies;
        list.clear();
        SimFrame frame;
        frame.mFocusArmy=int(t.Focus(pass));
        frame.mArmyStatsSyncRequested=true;
        for (U j=0;j<count;++j) if (t.Scores(pass,j))
            frame.mArmyScores[t.Index(pass,j)][Label(pass)]=t.Value(pass,j);
        world->Apply(frame);
        view.army=t.Focus(pass);
        for (U j=0;j<t.Armies(pass);++j) {
            auto& a=roster[j];
            a.mConstant.mIndex=j;
            a.mVariable.mUnknown160=!t.Alive(pass,j);
            auto& enemies=a.mVariable.mSets[ALLIANCE_Enemy];
            enemies=BVIntSet();
            for (U k=0;k<count;++k) if (t.Enemies(pass,j)&(1u<<k)) enemies.Add(k);
            list.push_back(&a);
        }
        services.world=t.World(pass)?world.get():nullptr;
        summary.Populate();
        Status(summary.populated,summary.localWon,summary.survivor,U(summary.byArmy.size()),U(summary.scores.size()));
        for (auto& [j,p]:summary.byArmy) {
            Player(j,p.slot,p.team,Bits(p.score),p.counters!=nullptr);
            if (p.counters) Check(&summary.scores.at(j)==p.counters);
        }
        for (auto& [j,row]:summary.scores) for (auto& [key,value]:row)
            std::printf(" s%d/%s/%08x",j,key.c_str(),Bits(value));
        for (auto* column:{&summary.players,&summary.winners,&summary.losers}) {
            std::printf(" |%u",U(column->capacity()));
            for (auto* p:*column) for (auto& [j,row]:summary.byArmy)
                if (&row==p) std::printf(" %d",j);
        }
        list.clear();
    }
};
} // namespace mpdata
int main(int argc,char** argv) {
    return mpdata::Run<mpdata::Native>(argc,argv);
}
