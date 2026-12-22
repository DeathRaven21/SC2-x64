#include "user_queries.h"
#include "statvalues.h"
#include "../unitinfo_fixture.h"

namespace worldselect {
struct Info : QueryHost {
    using QueryHost::QueryHost;
    void Run(QueryCase p) {
        Begin(p);
        stats32::Stats tree{};
        Call(0x40b650,{0,0,0,0,P(&tree)});
        units[0].data[0x200/4]=P(&tree);
        Script(InfoScript(p).c_str());
        Call(0x40b880,{0,0,0,0,P(&tree)});
        End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::advanceUnits,[](auto rules,unsigned n) {
        // The original Lua pcall error path unwinds through the MSVC runtime.
        SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
        stats32::PrepareValues();
        worldselect::RegisterUnitForms();
        for (auto ctor:{0x108e270,0x108e2d0,0x108e320,0x108e350,0x108e360}) Call(ctor);
        worldselect::Data grids;
        for (unsigned i=0;i<n;++i) worldselect::Info(grids,rules).Run({i});
    });
}
