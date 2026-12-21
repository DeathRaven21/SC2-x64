#pragma once
#include "worldview_native.h"
#include "worldinput_fixture.h"
#include "../src/moho/UserWorldInput.h"

namespace worldselect {
// Units in Native may hold Lua tables. Release them before closing the VM.
struct InputState { ScriptState ui; };
struct Input : InputState, Native {
    WorldCursor point;
    WorldOrderServices services;
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } widget;
    UserWorldInput input{world,services,widget};
    Input(Data& grids,RRuleGameRules* rules) : Native(grids,rules) {
        view.lua=ui.Get();view.army=0;
        VerifyInput(!ui.Run(inputScript,"@world"));
        lua_getglobal(view.lua,"world");
        VerifyInput(widget.Attach(LuaObject(view.lua,-1)));
        lua_settop(view.lua,0);
        point.valid=true;
        input.startTimer=[](auto timer,int ms) { Show(0xa0+U(timer));Show(ms);Show(1); };
        input.stopTimer=[](auto timer) { Show(0xb0+U(timer)); };
    }
    bool Send(U type,U key,U mods,U button=14) {
        MauiEvent event;
        event.type=EMauiEventType(type);event.keyCode=int(key);event.modifiers=mods;
        event.button=EMauiJoystickButton(button);event.control.Set(&widget);
        return input.Handle(event,point);
    }
    void ShowQueues() {
        for (auto& u:units) {
            const auto& entries=u.mQueue->Commands();
            Show(entries.size());
            for (auto& e:entries) Show(e.Get()->mConstant.mId);
        }
        VerifyInput(!lua_gettop(view.lua));
        lua_getglobal(view.lua,"result");
        std::printf("%s",lua_tostring(view.lua,-1));
        lua_pop(view.lua,1);
    }
};
} // namespace worldselect
