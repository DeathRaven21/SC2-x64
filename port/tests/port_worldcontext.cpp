#include "worldview_native.h"
#include "../src/moho/UserCommandMode.h"
#include "worldcontext_fixture.h"

namespace worldselect {
struct ContextQuery : Native {
    using Native::Native;
    void Probe(const Context& p) {
        ScriptState ui;
        view.lua=ui.Get();
        CheckContext(!ui.Run(script,"@context") && !ui.Run(p.init,"@setup"));
        SSTIArmyVariableData other[3];
        for (auto& a:other) orders.armies.push_back(&a);
        if (p.relation==1) army.mSets[ALLIANCE_Ally].Add(p.owner);
        if (p.relation==2) army.mSets[ALLIANCE_Enemy].Add(p.owner);
        view.army=p.observer?~0u:0u;
        WorldOrderServices services;
        auto prefs=p.separate?std::make_unique<ScriptState>():nullptr;
        if (prefs) {
            services.preferences=prefs->Get();
            CheckContext(!prefs->Run(script,"@prefs") && !prefs->Run(p.init,"@setup"));
        }
        services.spacing=p.spacing?.5f:0;
        WorldCursor cursor;
        cursor.valid=p.valid;
        cursor.position={11,6,8};
        cursor.hoveredCommand=p.hover;
        if (p.target<3) cursor.target.Set(&units[p.target]);
        for (U i=0;i<3;++i) {
            auto& u=units[i];
            auto* bp=u.mBlueprint->AsUnit();
            bp->mAir.mCanFly=p.fly[i];
            bp->mTransport.mStorageSize=4;bp->mTransport.mStorageSlots=p.slots;
            u.mLayer=ELayer(p.layers[i]);u.mFlags=p.flags[i];
            u.mBeingBuilt=p.building[i];
            u.mUnitVariable.mFlags68[1]=p.force[i];

            bp->mAI.mAttacker.mIgnoreAlliances=p.ignore;
            bp->mGeneral.mEnvironmental=p.env;
            auto& v=u.mUnitVariable;
            v.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(i==2?p.targetMask:p.mask);
            v.mAttributes.mUnknownB5=p.capture;v.mAttributes.mUnknownB6=p.repair;
            v.mFlags68[2]=p.attached;
            v.mUnknown20=(std::int64_t(p.state&~64u)<<32)|(p.state&64);
            u.mHealth=p.damage?10:50;u.mMaxHealth=50;
            if (i==p.target) u.mId.value|=(p.owner==4?255u:p.owner)<<20;
        }
        for (bool controller:{false,true}) {
            auto event=world.ContextEvent(cursor,p.keys,services,controller);
            Show(event.kind);Show(event.action);
            Show(event.blueprint?event.blueprint->mBlueprintOrdinal+1:0);
            Show(event.modifiers);Show(event.commandId);Show(event.index);
            CheckContext(event.target.Get()==cursor.target.Get() && event.valid==cursor.valid);
        }
        CheckContext(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"result");std::printf("%s",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
        if (prefs) {
            auto* L=prefs->Get();
            CheckContext(!lua_gettop(L));
            lua_getglobal(L,"result");std::printf(" %s",lua_tostring(L,-1));lua_pop(L,1);
        }
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    {
        Moho::ScriptState ui;
        worldselect::CheckContext(!ui.Run("function import() return {GetOption=error} end","@failure"));
        worldselect::CheckContext(!Moho::GetUserOption(ui.Get(),"test") && !lua_gettop(ui.Get()));
    }
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    auto data=worldselect::ContextCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::Contexts<worldselect::ContextQuery>(catalog.rules.get(),argc>1?std::atoi(argv[1]):4096);
}
