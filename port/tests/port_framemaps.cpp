#include "../src/moho/ArmyScore.h"
#include "../src/moho/ArmyResearch.h"
#include "framemaps_fixture.h"
#include <vector>

namespace framemaps {
struct Native {
    static void Scores(const Trial& q) {
        Moho::ArmyScoreTable scores;
        for (U j=0;j<q.ScoreCount();++j) {
            int key=int(q.Key(j));
            auto& score=scores[key];
            score[q.Name(j)]=1.f;
            Moho::ArmyScoreTable::value_type pair(key,score);
            Show(U(pair.second.size()));
        }
        Show(U(scores.size()));
        if (!scores.empty()) {
            Show(U(scores.begin()->first));
            Show(U(scores.rbegin()->first));
        }
    }
    static void Research(const Trial& q) {
        std::vector<Moho::STIResearchDefinitions> definitions;
        definitions.reserve(q.ArmyCount()+(q.i&1));
        for (U j=0;j<q.ArmyCount();++j) {
            auto& names=definitions.emplace_back();
            for (U k=0;k<q.Technologies(j);++k)
                names.emplace(q.Key(k),Moho::STIResearchInfo{q.Name(k),j+k});
            Show(U(names.size()));
        }
        definitions.erase(definitions.begin()+q.First(),definitions.begin()+q.End());
        for (auto& map:definitions) Show(U(map.size()));
        definitions.erase(definitions.begin(),definitions.begin()+q.First());
        decltype(definitions){}.swap(definitions);
        Check(!definitions.size() && !definitions.capacity());
    }
};
} // namespace framemaps
int main(int argc,char** argv) {
    return framemaps::Cases<framemaps::Native>(argc,argv);
}
