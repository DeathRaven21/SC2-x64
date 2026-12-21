#include "bliplua_fixture.h"
#include "reconcreate_native.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/ReconBlipLua.h"
#include "gpg/Archive.h"

namespace bliplua {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    CArmyImpl army[2];
    LuaInitGroups groups;
    ReconBlipBindings bindings{groups,&sim};
    reconcreate::Spec spec;
    RUnitBlueprint bp{"test",&spec};
    Unit source;
    ReconBlip blip;
    Native() {
        Unit::RegisterReflection();
        gpg::SER_RunHelpers();
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        CScriptObject::Register(L);
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(EntityMethods().Get(L).Push());lua_setglobal(L,"entities");
        sim.mArmies={army,army+1};
        army[0].mConstant.mArmyName="FIRST";
        army[1].mConstant.mArmyName="SECOND";
        Check(!vm.Run(setup,"@blip"));
        Check(!vm.Run("probe=moho.blip_methods.GetSource","@blip"));
        auto attach=[&](CScriptObject& o,const char* key) {
            lua_getglobal(L,key);
            Check(o.Attach(LuaObject(L,-1)));
            lua_pop(L,1);
        };
        ReconBlip old;
        attach(old,"expired");
        attach(source,"source");
        attach(blip,"contact");
        blip.mConstant.mBlueprint=&bp;
        blip.mPerArmy.resize(2);
    }
    std::string Test(Trial q) {
        for (U i=0;i<2;++i) {
            army[i].mConstant.mIndex=q.Index(i);
            blip.mPerArmy[i].mVisible=q.Visible(i);
            blip.mPerArmy[i].mFlags=q.Flags(i);
        }
        blip.mSource.Set(q.Attached()?&source:nullptr);
        bp.mBlueprintOrdinal=int(q.Ordinal());
        Check(!vm.Run(q.Program().c_str(),"@blip"));
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace bliplua

int main(int argc,char** argv) {
    return bliplua::Run<bliplua::Native>(argc,argv);
}
