#pragma once
#include "unit_transfer.h"
#include "transferlua_fixture.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/UnitTransferLua.h"
#include "../src/moho/EntityIdentityLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/CategoryLua.h"
#include "gpg/Archive.h"

namespace transferlua {
struct Native : Driver {
    LuaInitGroups groups;
    UnitTransferBindings bindings{groups,&sim};
    EntityIdentityBindings identity{groups,&sim};
    explicit Native(const Case& q):Driver(q) {
        gpg::SER_RunHelpers();
        if (!n) for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());
        lua_setglobal(L,"unit_methods");
        Check(EntityMethods().Get(L).Push());
        lua_setglobal(L,"entity_methods");
        army.mConstant.mArmyName="FIRST";
        target.mConstant.mArmyName="SECOND";
        sim.mArmies.push_back(&target);
        builder.mVariable.mUnknown114=q.Building();
        if (q.Attached()) builder.mAttachedEntities.emplace_back(&guards[0]);
    }
    void Category(const char* key,U mask) {
        EntityCategory cat;
        cat.mHelper.mRules=sim.mRules;
        for (U i=0;i<5;++i) if (mask&(1u<<i)) cat.mSet.Add(i);
        Check(MakeLuaCategory(L,cat).Push());
        lua_setglobal(L,key);
    }
    void Transfer(const Case& q) {
        int before=lua_gettop(L);
        // The campaign gives newly unloaded units to the player from a
        // Lua thread. Compare both native calling stacks with the original
        // VM's ordinary transfer result for the same input.
        auto code=q.Program();
        if (n%3==0) code="coroutine.wrap(function()\n"+code+"\nend)()";
        Check(!vm.Run(code.c_str(),"@transfer"));
        Check(lua_gettop(L)==before);
        auto& attr=builder.GetAttributes();
        Show(attr.mUnknownB4);Show(attr.mUnknownB5);Show(attr.mUnknownB6);
        Show(Bits(target.UnitCap()));Show(target.IgnoreUnitCap());
        Show(builder.IsDestroyed());Show(U(sim.mDestroyed.size()));
    }
};
} // namespace transferlua
