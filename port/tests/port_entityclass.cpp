#include "entity_class_world.h"

namespace entityclass {
struct Native : World {
    void Run(const Sample& s) {
        Check(!vm.Run(s.Start(),"@sample"));
        REntityBlueprint* types[]{&unit,&shot,&prop,&other};
        auto& bp=*types[s.kind];
        bp.mBlueprintId=s.name;
        bp.mDescription="alive";
        bp.mSource=s.source;
        bp.mScriptModule=s.path;
        bp.mScriptClass=s.cls;
        bp.mCollisionShape=COLSHAPE_Box;
        bp.mCollisionTestType=ECollisionTestType(s.kind);
        bp.mSizeX=bp.mSizeY=bp.mSizeZ=2;
        EntId id=db.Allocate(0x10000000);
        {
            Entity e(sim,bp,id,0x800);
            Check(db.Find(id)==&e && e.mSpatial->collision && e.mConstant.mBlueprint==&bp);
            std::printf("%d:%s:",lua_gettop(L),e.mStatsName.c_str());
            lua_settop(L,0);
            bool attached=e.Table().Type()==LUA_TTABLE;
            if (attached) CallEntityMethod(e,"Probe");
            Check(!lua_gettop(L));
            lua_getglobal(L,"result");
            std::printf("%u[%s]",U(attached),lua_tostring(L,-1));lua_pop(L,1);
        }
        sim.mStage958.Tick();
        Check(!db.Find(id));
    }
};
} // namespace entityclass
int main(int argc,char** argv) { return entityclass::Cases<entityclass::Native>(argc,argv); }
