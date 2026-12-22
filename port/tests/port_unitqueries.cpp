#include "userqueries_native.h"
#include "unitqueries_fixture.h"

namespace worldselect {
struct Queries : QueryHost {
    using QueryHost::QueryHost;
    void Run(QueryCase p) {
        Begin(p);
        auto& v=units[0].mUnitVariable;
        auto& fp=units[0].mBlueprint->mFootprint;
        fp.mSizeX=p.Size(0);
        fp.mSizeZ=p.Size(1);
        for (U j=0;j<2;++j) {
            v.mUnknown04[1+j]=p.State(j);
            v.mUnknownD4[j]={p.Id(j)};
            v.mUnknown2C[1+j]=p.Amount(j+9);
        }
        v.mUnknown78[0]=p.Name();
        for (U j=0;j<9;++j) v.mEconomy[j/3][j%3]=p.Amount(j);
        Script(queryScript);
        for (auto* key:{"shieldNow","shieldMax"}) {
            lua_getglobal(ui.Get(),key);
            VerifyInput(lua_type(ui.Get(),-1)==LUA_TNUMBER);
            Show(floats::Bits(lua_tonumber(ui.Get(),-1)));
            lua_pop(ui.Get(),1);
        }
        std::puts("");
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        worldselect::Data grids;
        for (unsigned i=0;i<n;++i) worldselect::Queries(grids,rules).Run({i});
    });
}
