#include "worldview_native.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/WorldCursorLua.h"
#include "../src/moho/UIWorldView.h"
#include "../src/moho/UIWorldViewLua.h"
#include "../src/moho/MauiControlLua.h"
#include "cursororder_fixture.h"

namespace worldselect {
struct Widget final : CScriptObject {
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};

struct CursorQuery : Native {
    using Native::Native;
    void Probe(const Context& p) {
        ScriptState ui;
        view.lua=ui.Get();
        CheckContext(!ui.Run(script,"@context") && !ui.Run(p.init,"@setup"));
        CheckContext(!ui.Run("widget={}","@widget"));
        Widget widget;
        lua_getglobal(view.lua,"widget");
        CheckContext(widget.Attach(LuaObject(view.lua,-1)));
        lua_settop(view.lua,0);
        SSTIArmyVariableData other[3];
        for (auto& a:other) orders.armies.push_back(&a);
        if (p.relation==1) army.mSets[ALLIANCE_Ally].Add(p.owner);
        if (p.relation==2) army.mSets[ALLIANCE_Enemy].Add(p.owner);
        view.army=p.observer?~0u:0u;
        WorldOrderServices services;
        services.spacing=p.spacing?.5f:0;
        services.controller=p.ignore;
        UserWorldInput input(world,services,widget);
        input.canConvert=p.damage;
        WorldCursorState state;
        auto& cursor=state.current;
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
        LuaInitGroups groups;
        CategoryLuaBindings categories(groups);
        groups.core.Apply(view.lua);
        lua_settop(view.lua,0);
        auto transport=MakeLuaCategory(view.lua,orders.rules->LookupCategory("TRANSPORTATION"));
        CheckContext(transport.Push());
        lua_setglobal(view.lua,"transport");
        CheckContext(!ui.Run("actor={}","@actor"));
        UserUnit actor;
        actor.mBlueprint=units[0].mBlueprint;
        lua_getglobal(view.lua,"actor");
        CheckContext(actor.Attach(LuaObject(view.lua,-1)));
        lua_settop(view.lua,0);
        CameraList cameras;
        draw::ViewportList views;
        WorldViewSession session{orders,services,cameras,views};
        session.current=state.current;
        MauiControlLua controls(view.lua);
        MAUI_RegisterWorldViewMethods(view.lua,session);
        CheckContext(!ui.Run("widget.GetJoystickAButtonOrder=moho.UIWorldView.GetJoystickAButtonOrder","@world"));
        WorldCursorLua bindings(widget,input,world,services,state,&orders);
        bindings.AttachUnit(actor);
        bindings.hasFocusOwner=p.capture;
        bindings.commandPanel=p.spacing?&view:nullptr;
        bindings.focusedControl=p.repair?&view:nullptr;
        CheckContext(!lua_gettop(view.lua));
        if (ui.Run(cursorScript,"@cursor")) {
            std::fprintf(stderr,"%s\n",lua_tostring(view.lua,-1));
            std::abort();
        }
        CheckContext(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"result");
        std::printf("%s",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::UNITCOMMAND_RegisterEnums();
    Moho::STI_RegisterStates();
    Moho::UserUnit::RegisterReflection();
    bindtest::Entities host;
    auto data=worldselect::ContextCatalog();
    bindtest::EntitiesSession catalog(data.c_str());
    catalog.Publish();
    worldselect::Contexts<worldselect::CursorQuery>(catalog.rules.get(),argc>1?std::atoi(argv[1]):1024);
}
