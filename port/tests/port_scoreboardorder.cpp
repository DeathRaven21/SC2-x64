#include "ScoreboardPlayer.h"
#include "scoreboardorder_fixture.h"
namespace scoreboardorder {
using namespace Moho::ui;
struct Native {
    std::vector<ScoreboardPlayer> players;
    explicit Native(Trial t):players(t.Size()) {
        for (U i=0;i<t.Size();++i) {
            players[i].player=int(i);
            players[i].score=t.Score(i);
        }
    }
    void CopyRecord(Trial t) {
        ScoreboardPlayer record;
        Check(record.player==-1 && record.score==-1 && record.army==-1 && record.team==-1 &&
              record.name.empty() && record.flag.empty() && record.faction.empty() &&
              !record.muted && !record.mic && !record.unknown6C && !record.unknown70);
        record={int(t.i+5),t.Name(),t.Score(0),t.Flag(),t.Faction(),bool(t.i&1),int(t.i%8),
                int(t.i%4),bool(t.i&2),t.i^234u,t.i+42};
        ScoreboardPlayer copy(record);
        record={};
        Check(copy.player==int(t.i+5) && copy.name==t.Name() && copy.score==t.Score(0) &&
              copy.flag==t.Flag() && copy.faction==t.Faction() && copy.muted==bool(t.i&1) &&
              copy.army==int(t.i%8) && copy.team==int(t.i%4) && copy.mic==bool(t.i&2) &&
              copy.unknown6C==(t.i^234u) && copy.unknown70==t.i+42);
        if (players.size()>1) std::printf(" %d",int(copy(&players.front(),&players.back())));
    }
    std::vector<U> Order(Trial,int budget) {
        std::vector<ScoreboardPlayer*> order;
        for (auto& player:players) order.push_back(&player);
        if (budget<0) SortScoreboard(order);
        else SortScoreboard(order,budget);
        std::vector<U> result;
        for (auto* p:order) result.push_back(p->player);
        return result;
    }
};
} // namespace scoreboardorder
int main(int argc,char** argv) { return scoreboardorder::Run<scoreboardorder::Native>(argc,argv); }
