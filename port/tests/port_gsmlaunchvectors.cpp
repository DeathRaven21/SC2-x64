#include "../src/moho/GSMLaunchVector.h"
#include "gsmlaunchvectors_fixture.h"

namespace launchvectors {
using namespace Moho;
using namespace Moho::gsm::launch;
struct Native {
    Armies groups;
    std::vector<std::string> names;
    std::vector<GSMPlayerData*> humans;
    GSMPlayerData markers[maxEntries];
    void Insert(Step s) {
        markers[s.n].mUnknown10=s.Seed();
        GameSessionManager::ArmyGroup g{{},s.Name(),s.Human(),s.Next()};
        g.players.reserve(s.Count()+4);
        for (U k=0;k<s.Count();++k) g.players.push_back(s.Player(k));
        auto name=s.ScenarioName();
        auto* human=s.Empty()?nullptr:&markers[s.n];
        U pos=s.At();
        auto a=InsertArmy(groups,pos,s.Alias()?groups[s.From()]:g);
        auto b=InsertName(names,pos,s.Alias()?names[s.From()]:name);
        auto c=InsertHuman(humans,pos,s.Alias()?humans[s.From()]:human);
        Check(a==groups.begin()+pos && b==names.begin()+pos && c==humans.begin()+pos);
        if (!s.Alias()) {
            g.players.clear();
            g.name.clear();
            name.clear();
            Check(a->players.size()==s.Count() && a->name==s.Name() && *b==s.ScenarioName().c_str());
        }
        Sizes(U(groups.capacity()),U(names.capacity()),U(humans.capacity()));
    }
    void Read(U j,Step s) {
        auto& g=groups.at(j);
        Check(g.name==s.Name() && g.players.size()==s.Count());
        for (U k=0;k<s.Count();++k) Check(g.players[k]==s.Player(k));
        Check(names.at(j)==s.ScenarioName().c_str());
        auto* player=humans.at(j);
        Check(player==(s.Empty()?nullptr:&markers[s.n]));
        Item(U(g.players.size()),U(g.players.capacity()),g.next,g.human,player?player->mUnknown10:~0u);
    }
    template<U width> static void Limit() {
        constexpr U max=0xffffffffu/width;
        Check(SimVectorCount<width>(max)==max && SimVectorAppendCapacity<width>(max-1)==max);
        try { SimVectorAppendCapacity<width>(max); Check(false); }
        catch (const std::length_error& e) { std::puts(e.what()); }
    }
    static void Limits() { Limit<0x34>(); Limit<4>(); Limit<4>(); }
};
} // namespace launchvectors

int main(int argc,char** argv) { return launchvectors::Run<launchvectors::Native>(argc,argv); }
