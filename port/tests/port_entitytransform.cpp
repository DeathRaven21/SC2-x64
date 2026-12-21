#include "freshscript.h"
#include "entitytransform_fixture.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityOrnament.h"
#include "../src/moho/EntityTransformLua.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/NavigationAgent.h"

namespace entitytransform {
using namespace Moho;
static void Play(Sim& s,const Trial& d) {
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    auto& army=*s.mArmies.at(0);
    auto create=[&](int ordinal,float x,float z) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(ordinal));
        Verify(bp);
        VTransform pose{{1,0,0,0},{x,d.spawnHeight,z}};
        auto* unit=s.mSpawn->CreateUnit({army,*bp,pose,int(d.layer)});
        Verify(unit);
        return unit;
    };
    auto* actor=create(d.Tank(),d.x,d.z);
    create(!d.Tank(),d.otherX,d.otherZ);
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RMeshBlueprint mesh{"mesh",&spec};
    unsigned id=AddOrnament(*actor,&mesh,-1,1.f);
    freshscript::Probe(s.mLua,"ornament="+std::to_string(id)+"\n"+d.probe);
    using armycreate::Show;
    for (auto* key:{"first","second","same"}) {
        lua_getglobal(s.mLua,key);
        Show(mapcosts::Bits(lua_tonumber(s.mLua,-1)));
        lua_pop(s.mLua,1);
    }
    auto words=[](const VTransform& pose) {
        U fields[7];
        std::memcpy(fields,&pose,sizeof fields);
        for (auto w:fields) Show(w);
    };
    auto& v=actor->mVariable;
    words(v.mOrnaments.at(0).mTransform);
    Verify(RemoveOrnament(*actor,id));
    auto trace=[&] {
        Show(mapcosts::Bits(v.mUnknown64));
        for (auto* pose:{&v.mTransform28,&v.mTransform44,&actor->mPendingCoords}) words(*pose);
        auto* nav=actor->mNavigationAgent;
        Show(bool(nav));
        if (nav) for (auto f:{nav->mFacingX,nav->mFacingZ,nav->mHeading}) Show(mapcosts::Bits(f));
    };
    trace();
    freshscript::Probe(s.mLua,d.advance);
    trace();
}
} // namespace entitytransform
int main(int argc,char** argv) {
    return freshscript::Cases<entitytransform::Trial,Moho::EntityTransformBindings>(
        argc,argv,entitytransform::Play);
}
