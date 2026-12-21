#include "freshscript.h"
#include "entityquery_fixture.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityQueryLua.h"

namespace entityquery {
using namespace Moho;
static void Play(Sim& s,const Trial& d) {
    Verify(EntityMethods().Get(s.mLua).Push());
    lua_setglobal(s.mLua,"entity_methods");
    auto& army=*s.mArmies.at(0);
    auto* factory=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    Verify(factory);
    VTransform pose{{1,0,0,0},{d.x,d.spawnHeight,d.z}};
    if (d.Rotated()) pose.rotation={0,0,1,0};
    auto* builder=s.mSpawn->CreateUnit({army,*factory,pose,int(d.layer)});
    Verify(builder);
    freshscript::Probe(s.mLua,d.probe);
}
} // namespace entityquery

int main(int argc,char** argv) {
    return freshscript::Cases<entityquery::Trial,Moho::EntityQueryBindings>(argc,argv,entityquery::Play);
}
