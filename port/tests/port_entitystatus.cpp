#include "freshscript.h"
#include "entitystatus_fixture.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/ReclaimLua.h"
#include "../src/moho/Prop.h"
#include "../src/moho/EntityStatusLua.h"

namespace entitystatus {
using namespace Moho;
struct Forms {
    ReclaimLuaBindings reclaim;
    EntityStatusBindings status;
    explicit Forms(LuaInitGroups& g) : reclaim(g),status(g) {}
};
static void Play(Sim& s,const Trial& d) {
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    auto& army=*s.mArmies.at(0);
    auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(d.tank));
    Verify(bp);
    VTransform origin{{1,0,0,0},{d.x,d.spawnHeight,d.z}};
    auto* actor=s.mSpawn->CreateUnit({army,*bp,origin,int(d.layer)});
    Verify(actor);
    auto& v=actor->mVariable;
    v.mUnknown18=int(d.flags);
    if (d.dead) {
        v.mUnknown1C[0]=0;
        v.mUnknown115=true;v.mUnknown116=false;
        actor->mUnknown9B1=true;
    }
    freshscript::Probe(s.mLua,d.prepare);
    auto* prop=s.mEntities->Find(EntId{0x2ff00000});
    Verify(prop && prop->AsProp());
    prop->mVariable.mUnknown115=true;
    prop->mVariable.mUnknown116=false;
    prop->mVariable.mUnknown1C[0]=0;
    freshscript::Probe(s.mLua,d.probe);
    // The original comparison host cannot unwind a Lua error through the
    // game's CRT, so check the invalid-name diagnostic on the native VM.
    if (d.order==123) freshscript::Probe(s.mLua,R"(
local e,u=entity_methods,actor
local ok,msg=pcall(e.IsEntityState,u,'not_an_entity_state')
assert(not ok and string.find(msg,'Invalid enum value') and string.find(msg,'DoNotTarget'))
)");
    using armycreate::Show;
    for (auto* item:{&v,&prop->mVariable}) {
        Show(U(item->mUnknown18));
        for (float f:{item->mUnknown1C[0],item->mUnknown1C[1]}) Show(mapcosts::Bits(f));
        Show(U(item->mUnknown115)|(U(item->mUnknown116)<<8));
    }
    Show(bool(actor->mUnitMotion));Show(bool(actor->mCommandQueue));Show(bool(actor->mAlternateQueue));
    Show(bool(actor->mCommandIL));Show(bool(actor->mNavigationAgent));
}
} // namespace entitystatus
int main(int argc,char** argv) {
    return freshscript::Cases<entitystatus::Trial,entitystatus::Forms>(argc,argv,entitystatus::Play);
}
