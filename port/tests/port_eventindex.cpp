#include "../src/moho/AiEventLinks.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "eventindex_fixture.h"
#include <iterator>

namespace eventindex {
using namespace Moho;
struct Native {
    SkirmishEventLinks events;
    decltype(AiSkirmishStrategicManager::mFlags) flags;
    AiSkirmishEvent targets[7]{};
    U Size() const { return U(events.size()); }
    template<class T> static auto Hint(T& tree,U hint) {
        return hint==~0u ? tree.end():std::next(tree.begin(),hint%(tree.size()+1));
    }
    void Add(U seed,U hint) {
        std::vector<AiSkirmishEvent*> links;
        for (U j=0;j<seed%6;++j) {
            U id=Link(seed,j);
            links.push_back(id?targets+id-1:nullptr);
        }
        auto it=events.emplace_hint(Hint(events,hint),Key(seed),links);
        Check(it->first==Key(seed));
        Show(U(it->second.size()));
        auto name=Name(seed);
        auto flag=flags.emplace_hint(Hint(flags,hint),name,bool(seed&1));
        Check(flag->first==name);
        Show(flag->second);
    }
    void Erase(U index) {
        auto it=events.erase(std::next(events.begin(),index));
        Show(it==events.end()?~0u:U(it->first));
    }
    void Trace() const {
        Show(Size());
        for (auto& [key,links]:events) {
            Show(U(key));Show(U(links.size()));
            for (auto* p:links) Show(p?U(p-targets)+1:0);
        }
        Show(U(flags.size()));
        for (auto& [name,value]:flags) Flag(name.data(),U(name.size()),value);
    }
    static void Cleanup() {}
};
} // namespace eventindex

int main(int argc,char** argv) { return eventindex::Cases<eventindex::Native>(argc,argv); }
