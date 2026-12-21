#include "freshscript.h"
#include "entitystate_fixture.h"
#include "../src/moho/WarpLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityStateLua.h"
#include "../src/moho/NavigationAgent.h"

namespace entitystate {
using namespace Moho;
struct Bindings {
    EntityStateBindings state;
    WarpLuaBindings warp;
    explicit Bindings(LuaInitGroups& groups):state(groups),warp(groups) {}
};
static void Play(Sim& s,const Trial& d) {
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    auto& army=*s.mArmies.at(0);
    auto* factory=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(d.Tank()?1:0));
    Verify(factory);
    VTransform pose{{1,0,0,0},{d.x,d.spawnHeight,d.z}};
    auto* builder=s.mSpawn->CreateUnit({army,*factory,pose,int(d.layer)});
    Verify(builder);
    freshscript::Probe(s.mLua,d.probe);
    using armycreate::Show;
    auto& e=*builder;
    auto& v=e.mVariable;
    for (auto x:{e.mUnknown238,e.mUnknown23C,e.mUnknown240,e.mUnknown244,int(v.mVisibility)})
        Show(U(x));
    Show(mapcosts::Bits(v.mUnknown1C[0]));
    Show(mapcosts::Bits(v.mUnknown1C[1]));
    auto transforms=[&] {
        for (auto* pose:{&v.mTransform28,&v.mTransform44,&e.mPendingCoords}) {
            U words[7];
            std::memcpy(words,pose,sizeof words);
            for (auto word:words) Show(word);
        }
        auto* nav=e.mNavigationAgent;
        Show(bool(nav));
        if (nav) {
            for (float value:{nav->mPosition.x,nav->mPosition.y,nav->mPosition.z,
                              nav->mFacingX,nav->mFacingZ,nav->mHeading})
                Show(mapcosts::Bits(value));
        }
    };
    transforms();
    freshscript::Probe(s.mLua,d.warp);
    transforms();
}
} // namespace entitystate

int main(int argc,char** argv) {
    return freshscript::Cases<entitystate::Trial,entitystate::Bindings>(argc,argv,entitystate::Play);
}
