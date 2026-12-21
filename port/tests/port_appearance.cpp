#include "freshmodel.h"
#include "appearance_fixture.h"
#include "../src/moho/EntityAppearanceLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityQueryLua.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ReclaimLua.h"

namespace appearance {
using namespace Moho;
struct Forms {
    ReclaimLuaBindings reclaim;
    EntityQueryBindings queries;
    EntityAppearanceBindings appearance;
    Forms(LuaInitGroups& g):reclaim(g),queries(g),appearance(g) {}
};
template<class T> static void Words(const T& value) {
    U copy[sizeof(T)/4];
    std::memcpy(copy,&value,sizeof copy);
    for (auto x:copy) armycreate::Show(x);
}
static void Play(Sim& s,const Trial& d) {
    using armycreate::Show;
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    auto& army=*s.mArmies.at(0);
    auto* factory=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    Verify(factory);
    VTransform origin{{1,0,0,0},{d.x,d.spawnHeight,d.z}};
    auto* actor=s.mSpawn->CreateUnit({army,*factory,origin,int(d.layer)});
    Verify(actor);
    freshscript::Probe(s.mLua,d.prepare);
    auto* prop=s.mEntities->Find(EntId{0x2ff00000});
    Verify(prop && prop->AsProp());
    freshscript::Model mesh(actor,d.name);
    if (d.Match()) mesh.Install(prop);
    freshscript::Probe(s.mLua,d.probe);
    for (auto* key:{"boneX","boneY","boneZ"}) {
        lua_getglobal(s.mLua,key);
        Show(mapcosts::Bits(lua_tonumber(s.mLua,-1)));
        lua_pop(s.mLua,1);
    }
    auto* col=prop->mSpatial->collision.get();
    Show(bool(col));
    if (col) {
        Words(prop->mSpatial->bounds);
        if (auto* box=col->GetBox()) Words(*box);
        else Words(*col->GetSphere());
        Words(col->GetOffset());
    }
    Show(prop->mUnknown1D8);
    Show(bool(prop->mVariable.mScmResource));
    Show(prop->mVariable.mUnknown11A);
    Show(prop->mVariable.mUnknown116);
    for (int index:{-1,0,actor->BoneCount()-1,actor->BoneCount()}) {
        auto* name=actor->BoneName(index);
        std::printf("[%s]",name ? name:"-");
    }
    prop->mDirty.Unlink();
    freshscript::Probe(s.mLua,d.visibility);
    Show(prop->mVariable.mUnknown119);
    Show(!prop->mDirty.Empty());
    auto pose=prop->mSpatial->pose;
    Show(U(s.mEntityPoses.size()));
    if (pose) {
        Verify(s.mEntityPoses.back().second==pose);
        Show(s.mEntityPoses.back().first.value);
        Show(pose==actor->mActor->mPose);
        Words(pose->mTransform);
        Show(U(pose->mBones.size()));
    }
}
} // namespace appearance

int main(int argc,char** argv) {
    appearance::Input(argc,argv);
    return freshscript::Cases<appearance::Trial,appearance::Forms>(argc,argv,appearance::Play);
}
