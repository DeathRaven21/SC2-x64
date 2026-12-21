#include "entityloops_fixture.h"
#include "../src/moho/EntityMarkerLua.h"
#include "../src/moho/Entity.h"
#include <iterator>

namespace loops {
using namespace Moho;
struct Native {
    Sim sim;
    Entity actor{&sim};
    STIStringMap original;
    STISharedStrings snapshot;
    explicit Native(U i) : original(Expected(i)),snapshot(new STIStringMap(original)) {
        actor.mVariable.mStrings=snapshot;
    }
    void Lookup(const std::string& tag) {
        auto& copy=*snapshot;
        auto range=copy.equal_range(tag);
        const auto& view=copy;
        Check(view.equal_range(tag)==std::make_pair(STIStringMap::const_iterator(range.first),
                                                   STIStringMap::const_iterator(range.second)));
        Check(view.lower_bound(tag)==range.first);
        Number(U(std::distance(copy.begin(),range.first)));
        Number(U(std::distance(copy.begin(),range.second)));
    }
    void Set(const std::string& tag,const char* event) {
        auto& now=actor.mVariable.mStrings;
        auto previous=now;
        actor.mDirty.Unlink();
        SetEntityAmbientSound(actor,event,tag);
        Number(previous==now);
        Number(!actor.mDirty.Empty());
        Number(bool(now));
        if (now) Emit(*now);
    }
    void Finish(U) {
        Check(original==*snapshot);
        Emit(*snapshot);
        actor.mVariable.mStrings.reset();
        Check(snapshot.use_count()==1);
    }
};
} // namespace loops
int main(int argc,char** argv) { return loops::Run<loops::Native>(argc,argv); }
