#include "materialize_native.h"
#include "../src/moho/UnitCreated.h"
#include "../src/moho/SimSpawn.h"
#include "unitcreated_fixture.h"

namespace materialize {
struct NativeCreated : Native {
    using Native::Native;
    void Spawn(U i) {
        Check(!vm.Run(spawnScript,"@created"));
        if (i%11==1) Check(!vm.Run("actor.OnCreate=function() error('ctor') end","@ctorerror"));
        if (i%7==4) Check(!vm.Run("actor.OnStartBeingBuilt=false","@disable"));
        if (i&256) rules.rogue.mSet.Add(9);
        sim.mLua=L;
        unit.mUnitVariable.mUnknown20=0x100098760000ll;
        SUnitCreationData request(army,bp,VTransform{},0,i%3==1?&builder:nullptr,bool(i&4));
        if (i%5) {
            lua_getglobal(L,"payload");request.mData=LuaObject(L,-1);
            lua_settop(L,0);
        }
        NotifyUnitCreated(unit,request);
        Show(unit.mVariable.mUnknown114+2*unit.mVariable.mUnknown116);
        Show(U(unit.mUnitVariable.mUnknown20>>32));
        Check(!unit.CScriptObject::mWeakHead);
    }
};
} // namespace materialize

int main(int argc,char** argv) {
    return materialize::SpawnCases<materialize::NativeCreated>(argc,argv);
}
