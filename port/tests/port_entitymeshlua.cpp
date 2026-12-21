#include "freshmodel.h"
#include "entitymeshlua_fixture.h"
#include "../src/moho/EntityBoneLua.h"
#include "../src/moho/EntityGeometryLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityMeshLua.h"
#include "../src/moho/MeshBlueprint.h"

namespace entitymeshlua {
using namespace Moho;
struct Forms {
    EntityGeometryBindings geometry;
    EntityMeshBindings mesh;
    explicit Forms(LuaInitGroups& groups) : geometry(groups),mesh(groups) {}
};
struct Spec : ISpec {
    int calls=0,last=0;
    int NextBlueprintOrdinal() override { return 12345; }
    LuaObject GetBlueprint(lua_State* L,int i) override {
        ++calls;last=i;
        lua_getglobal(L,"generated");
        LuaObject value(L,-1);
        lua_pop(L,1);
        return value;
    }
};
static void Play(Sim& s,const Trial& d) {
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    auto& army=*s.mArmies.at(0);
    auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    Verify(bp);
    VTransform origin{{1,0,0,0},{d.x,d.spawnHeight,d.z}};
    auto* actor=s.mSpawn->CreateUnit({army,*bp,origin,int(d.layer)});
    Verify(actor);
    freshscript::Model model(actor,d.name);
    Spec spec;
    RMeshBlueprint mesh{"hull",&spec};
    actor->mVariable.mMesh=&mesh;
    actor->mDirty.Unlink();
    freshscript::Probe(s.mLua,d.probe);
    using armycreate::Show;
    Show(spec.calls);Show(spec.last);Show(!actor->mDirty.Empty());
    auto v=actor->mVariable.mUnknown0C;
    for (float f:{v.x,v.y,v.z}) Show(mapcosts::Bits(f));
    for (U j=1;j<=13;++j) {
        freshscript::Probe(s.mLua,"inspect("+std::to_string(j)+")");
        for (auto* key:{"bx","by","bz","dx","dy","dz"}) {
            lua_getglobal(s.mLua,key);
            Show(mapcosts::Bits(lua_tonumber(s.mLua,-1)));
            lua_pop(s.mLua,1);
        }
        lua_getglobal(s.mLua,"picked");
        LuaArgument arg(s.mLua,-1);
        // The x86 flag only controls the unused numeric range probe.
        Show(U(LuaBoneIndex(*actor,arg)));
        Show(U(LuaBoneIndex(*actor,arg)));
        auto p=LuaBonePosition(*actor,arg);
        for (float f:{p.x,p.y,p.z}) Show(mapcosts::Bits(f));
        lua_pop(s.mLua,1);
    }
    actor->mVariable.mMesh=nullptr;
}
} // namespace entitymeshlua
int main(int argc,char** argv) {
    return freshscript::Cases<entitymeshlua::Trial,entitymeshlua::Forms>(argc,argv,entitymeshlua::Play);
}
