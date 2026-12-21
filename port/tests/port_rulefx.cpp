#include "rule_bindings.h"
#include "rulefx_fixture.h"

namespace rulefx {
using namespace bindtest;
struct Driver : Session {
    using Session::Session;
    template<class T> std::string Entries(const RuleEffectIndex<T>& index) const {
        Check(index.size() && index.size()<=2);
        auto result=bpdata::U32(unsigned(index.size()));
        for (const auto& entry:index) {
            Check(entry.second->mSpec==rules.get());
            result+=bpdata::U32(entry.first)+Snapshot(entry.second);
        }
        return result;
    }
    std::string Record(unsigned kind) const {
        Check(!rules->NextBlueprintOrdinal());
        return Global("input")+Global("__blueprints")+
            (kind==0 ? Entries(rules->mTrails) : kind==1 ? Entries(rules->mEmitters) : Entries(rules->mBeams));
    }
};
}
int main(int argc,char** argv) {
    bindtest::Metadata(Moho::RuleEffectBindings);
    return rulefx::Run<rulefx::Driver>(argc>1 ? std::atoi(argv[1]) : 96);
}
