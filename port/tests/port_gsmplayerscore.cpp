#include "GSMPlayerScore.h"
#include "GSMPlayerData.h"
#include "ArmyVariableData.h"
#include "gsmplayerscore_fixture.h"
#include <iterator>

namespace gsmplayerscore {
using namespace Moho;
static void Report(const GSMPlayerScore& s,U count) {
    U stats[]={
        Bits(s.totalScore),
        Bits(s.timePlayed),
        Bits(s.unitsBuilt),
        Bits(s.experimentalsBuilt),
        Bits(s.unitsKilled),
        Bits(s.enemiesKilled),
        Bits(s.experimentalsDestroyed),
        Bits(s.commandersDestroyed),
        Bits(s.damageDealt),
        Bits(s.damageReceived),
        Bits(s.massProduced),
        Bits(s.massConsumed),
        Bits(s.massReclaimed),
        Bits(s.energyProduced),
        Bits(s.energyConsumed),
        Bits(s.researchProduced),
        Bits(s.researchIncome),
        Bits(s.unitsUnlocked),
        Bits(s.researchLearned),
        Bits(s.experienceEarned),
    };
    Fields(s.user,s.player,s.survived,s.team,Bits(s.weight),stats,count);
}
struct Native {
    GSMPlayerScores entries;
    Native() { Report(GSMPlayerScore{},0); }
    void Add(Trial t,U n) {
        GSMPlayerData player;
        player.mId=static_cast<long long>(t.User(n));
        player.mUnknown10=t.Player(n);
        player.mUnknown24=t.Team(n);
        IArmy army;
        army.mVariable.mUnknown160=t.Defeated(n);
        ArmyScore stats;
        for (U k=0;k<21;++k)
            if (t.Present(n,k)) stats[labels[k]]=t.Value(n,k);
        GSMPlayerScore score(player,army,stats);
        auto pos=InsertScore(entries,score);
        Check(pos!=entries.end() && pos->player==player.mUnknown10);
        Report(*pos,U(stats.size()));
    }
    void Show() {
        std::printf(" [%zu]",entries.size());
        for (const auto& score:entries) std::printf(".%u",score.player);
        for (auto it=entries.rbegin();it!=entries.rend();++it) std::printf("r%u",it->player);
    }
    void Erase(U first,U last) {
        auto after=std::next(entries.begin(),last);
        Check(entries.erase(std::next(entries.begin(),first),after)==after);
    }
};
} // namespace gsmplayerscore
int main(int argc,char** argv) { return gsmplayerscore::Run<gsmplayerscore::Native>(argc,argv); }
