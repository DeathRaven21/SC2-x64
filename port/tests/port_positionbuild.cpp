#include "ai_placement.h"
#include "positionbuild_fixture.h"
#include "../src/moho/PositionQuery.h"

namespace positionbuild {
using namespace Moho;
struct Native : aiplacement::Native {
    PositionQuery& query=game.self.NewPositionQuery();
    void Begin(const std::vector<V>& v) { query.Reset();query.SetCandidates(v); }
    void AvoidDeposits() { query.AvoidDeposits(target); }
    void AvoidOrigin(V p) { query.AvoidOrigin(p,target); }
    void Buildable(int margin,bool noMass) { query.Buildable(target,margin,noMass ? &world.args:nullptr); }
    U invocation=0;
    void Count(bool greater,int limit,float radius,int side) {
        auto category=data.structures;
        if (invocation++%12<6) category.mSet.Add(1536);
        query.UnitCount(greater ? PositionQuery::Compare::Greater:PositionQuery::Compare::Less,
                        limit,category,radius,EAlliance(side));
    }
    void ShowResult() {
        auto& v=query.First();
        std::printf(" %x.%x",placement::Bits(v.x),placement::Bits(v.z));
    }
};
} // namespace positionbuild

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return positionbuild::Cases<positionbuild::Native>(argc,argv);
}
