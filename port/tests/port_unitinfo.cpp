#include "userqueries_native.h"
#include "../src/moho/StatValues.h"
#include "unitinfo_fixture.h"

namespace worldselect {
struct Info : QueryHost {
    using QueryHost::QueryHost;
    struct Tree final : Stats<StatItem> {};
    void Run(QueryCase p) {
        Begin(p);
        units[0].mUnitConstant.mStats=std::make_shared<Tree>();
        Script(InfoScript(p).c_str());
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        worldselect::Data grids;
        for (unsigned i=0;i<n;++i) worldselect::Info(grids,rules).Run({i});
    });
}
