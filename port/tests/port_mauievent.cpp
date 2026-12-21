#include "mauievent_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/MauiEvent.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace mauevent {
using namespace Moho;
template<class T> void Describe() {
    auto* t=static_cast<gpg::REnumType*>(bptest::Describe<T>());
    Check(t->IsEnumType()==t);
    std::printf("%s",t->mPrefix);
    for (auto& e:t->mEnums) std::printf(" %d=%s",e.mValue,e.mName);
    std::puts("");
    T value{};
    for (T* p:{&value,static_cast<T*>(nullptr)}) {
        auto ref=gpg::REF_Make(p);
        Check(ref.mType==t && ref.mObj==p);
    }
}
void Test(U n) {
    MAUI_RegisterEventTypes();
    Describe<EMauiEventType>();
    Describe<EMauiJoystickAxis>();
    Describe<EMauiJoystickButton>();
    ScriptState ui;
    auto* L=ui.Get();
    Check(!ui.Run(script,"@events"));
    lua_getglobal(L,"view");
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    };
    std::unique_ptr<CScriptObject> object=std::make_unique<Control>();
    Check(object->Attach(LuaObject(L,-1)));
    lua_settop(L,0);
    lua_pushinteger(L,42);
    MauiEvent e;
    for (U i=0;i<n;++i) {
        Sample s(i);
        e.type=EMauiEventType(s.type);
        e.idleTime=s.idle;e.x=s.x;e.y=s.y;
        e.wheelRotation=s.rotation;e.wheelDelta=s.delta;
        e.keyCode=s.key;e.rawKeyCode=s.raw;e.modifiers=s.modifiers;
        e.control.Set(s.control?object.get():nullptr);
        e.axis=EMauiJoystickAxis(s.axis);
        e.joystickX=s.stickX;e.joystickY=s.stickY;
        e.trigger=s.trigger;e.button=EMauiJoystickButton(s.button);
        bool result=HandleMauiEvent(*object,e,s.repeater);
        Check(lua_gettop(L)==1 && lua_tointeger(L,1)==42);
        lua_getglobal(L,"result");
        Check(lua_isstring(L,-1));
        std::printf("%d %s\n",result,lua_tostring(L,-1));
        lua_pop(L,1);
        lua_pushliteral(L,"");
        lua_setglobal(L,"result");
    }
    Check(!ui.Run("view.HandleEvent=nil","@missing"));
    Check(!HandleMauiEvent(*object,e));
    Check(!ui.Run("view.HandleEvent=function() error('stop') end","@failure"));
    Check(!HandleMauiEvent(*object,e));
    // The repeater may close its own control before the main handler.
    lua_pushlightuserdata(L,&object);
    lua_pushcclosure(L,[](lua_State* state) {
        static_cast<std::unique_ptr<CScriptObject>*>(lua_touserdata(state,lua_upvalueindex(1)))->reset();
        return 0;
    },1);
    lua_setglobal(L,"closeView");
    Check(!ui.Run("view.HandleRepeaterEvent=closeView","@close"));
    e.control.Set(object.get());
    Check(!HandleMauiEvent(*object,e,true) && !object && !e.control.Get());
    Check(lua_gettop(L)==1 && lua_tointeger(L,1)==42);
    lua_pop(L,1);
}
} // namespace mauevent
int main(int argc,char** argv) {
    mauevent::Test(argc>1?std::atoi(argv[1]):2048);
}
