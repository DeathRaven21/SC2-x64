#include "lua_vector_vm.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimSpatialLua.h"
#include "flightlua_fixture.h"

namespace flight {
struct Native : luavectors::Native {
    Moho::Sim sim;
    Moho::LuaInitGroups groups;
    Moho::SimSpatialLuaBindings spatial{groups,&sim};
    Native() {
        sim.mLua=L;
        for (auto* fn=groups.sim.First();fn;fn=fn->Next()) {
            if (std::strcmp(fn->Name(),"SortEntitiesByDistanceXZ")==0) break;
            Metadata(fn->Name(),fn->Category(),fn->Help());
        }
        groups.sim.Apply(L);
    }
    void CheckResidual() { Run("function checkz(z) assert(z==0) return z end"); }
    void Gravity(float value) { sim.mPhysConstants->mGravity.y=value; }
};
} // namespace flight

int main(int argc,char** argv) {
    return flight::Cases<flight::Native>(argc,argv);
}
