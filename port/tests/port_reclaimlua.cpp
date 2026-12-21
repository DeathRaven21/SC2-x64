#include "freshscript.h"
#include "reclaimlua_fixture.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ReclaimLua.h"

namespace reclaimlua {
using namespace Moho;
static void Play(Sim& s,const Trial& d) {
    using armycreate::Show;
    auto& army=*s.mArmies.at(0);
    auto* factory=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(0));
    Verify(factory);
    auto* builder=s.mSpawn->CreateUnit({army,*factory,VTransform{{1,0,0,0},{d.x,d.spawnHeight,d.z}},int(d.layer)});
    Verify(builder);
    if (d.WithBuilder()) {
        for (U j=0;j<3;++j) builder->GetAttributes().mValues[21+j]=d.Modifier(j);
        auto* product=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(1));
        VTransform pose{{1,0,0,0},{d.x+16,d.spawnHeight,d.z}};
        Verify(product && s.mSpawn->CreateUnit({army,*product,pose,int(d.layer),builder}));
    }
    // The shipped death script makes this call on a separate Lua thread.
    int top=lua_gettop(s.mLua);
    auto probe=d.WithBuilder() ? "assert(coroutine.resume(coroutine.create(function()\n"+
        d.probe+"\nend)))" : d.probe;
    freshscript::Probe(s.mLua,probe);
    Verify(lua_gettop(s.mLua)==top);
    auto* e=s.mEntities->Find(EntId{0x2ff00000});
    Verify(e && e->AsProp() && ActivePropInstances()==1);
    auto* p=e->AsProp();
    auto& pos=p->mVariable.mTransform28.position;
    Show(bool(p->mArmy));
    Show(p->mConstant.mUnknown0C);
    for (auto v:{p->mReclaimMass,p->mReclaimEnergy,p->mReclaimTime,pos.x,pos.y,pos.z})
        Show(mapcosts::Bits(v));
}
} // namespace reclaimlua

int main(int argc,char** argv) {
    return freshscript::Cases<reclaimlua::Trial,Moho::ReclaimLuaBindings>(argc,argv,reclaimlua::Play);
}
