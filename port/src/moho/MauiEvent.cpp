#include "MauiEvent.h"
#include "SerializedEnum.h"
#include <iterator>
extern "C" {
#include <lua.h>
}

namespace Moho {
void MAUI_RegisterEventTypes() {
    // These three descriptors have no load/save helpers. The original
    // order differs from numeric order for key events and the no-button value.
    static constexpr gpg::REnumValue events[]={
        {MET_MouseMotion,"MET_MouseMotion"},
        {MET_MouseEnter,"MET_MouseEnter"},
        {MET_MouseHover,"MET_MouseHover"},
        {MET_MouseExit,"MET_MouseExit"},
        {MET_ButtonPress,"MET_ButtonPress"},
        {MET_ButtonDClick,"MET_ButtonDClick"},
        {MET_ButtonRelease,"MET_ButtonRelease"},
        {MET_WheelRotation,"MET_WheelRotation"},
        {MET_KeyDown,"MET_KeyDown"},
        {MET_KeyUp,"MET_KeyUp"},
        {MET_Char,"MET_Char"},
        {MET_JoystickAnalogMotion,"MET_JoystickAnalogMotion"},
        {MET_JoystickButtonPress,"MET_JoystickButtonPress"},
        {MET_JoystickButtonDClick,"MET_JoystickButtonDClick"},
        {MET_JoystickButtonHeld,"MET_JoystickButtonHeld"},
        {MET_JoystickButtonRelease,"MET_JoystickButtonRelease"},
        {MET_JoystickConnected,"MET_JoystickConnected"},
        {MET_JoystickDisconnected,"MET_JoystickDisconnected"},
        {MET_JoystickIdleBeat,"MET_JoystickIdleBeat"},
        {MET_JoystickWakeIdle,"MET_JoystickWakeIdle"}
    };
    static detail::SerializedEnumInfo eventsType(typeid(EMauiEventType),"EMauiEventType",
        ".?AW4EMauiEventType@Moho@@","MET_",events,std::size(events));
    static constexpr gpg::REnumValue axes[]={
        {EMJA_None,"EMJA_None"},
        {EMJA_LeftThumbstick,"EMJA_LeftThumbstick"},
        {EMJA_RightThumbstick,"EMJA_RightThumbstick"},
        {EMJA_LeftTrigger,"EMJA_LeftTrigger"},
        {EMJA_RightTrigger,"EMJA_RightTrigger"}
    };
    static detail::SerializedEnumInfo axesType(typeid(EMauiJoystickAxis),"EMauiJoystickAxis",
        ".?AW4EMauiJoystickAxis@Moho@@","EMJA_",axes,std::size(axes));
    static constexpr gpg::REnumValue buttons[]={
        {EMJB_None,"EMJB_None"},
        {EMJB_Start,"EMJB_Start"},
        {EMJB_Back,"EMJB_Back"},
        {EMJB_A,"EMJB_A"},
        {EMJB_B,"EMJB_B"},
        {EMJB_X,"EMJB_X"},
        {EMJB_Y,"EMJB_Y"},
        {EMJB_LeftShoulder,"EMJB_LeftShoulder"},
        {EMJB_RightShoulder,"EMJB_RightShoulder"},
        {EMJB_DPadUp,"EMJB_DPadUp"},
        {EMJB_DPadDown,"EMJB_DPadDown"},
        {EMJB_DPadLeft,"EMJB_DPadLeft"},
        {EMJB_DPadRight,"EMJB_DPadRight"},
        {EMJB_LeftThumb,"EMJB_LeftThumb"},
        {EMJB_RightThumb,"EMJB_RightThumb"}
    };
    static detail::SerializedEnumInfo buttonsType(typeid(EMauiJoystickButton),"EMauiJoystickButton",
        ".?AW4EMauiJoystickButton@Moho@@","EMJB_",buttons,std::size(buttons));
}

namespace {
struct Stack {
    lua_State* state;
    int top=lua_gettop(state);
    ~Stack() { lua_settop(state,top); }
};

template<class T> void EnumField(lua_State* L,const char* key,T value) {
    auto ref=gpg::REF_Make(&value);
    auto name=ref.mType->GetLexical(ref);
    lua_pushstring(L,name.c_str());
    lua_setfield(L,-2,key);
}

bool Invoke(CScriptObject& object,const char* method,const MauiEvent& input) {
    auto* L=object.Table().State();
    if (!L) return false;
    Stack restore{L};
    std::vector<LuaObject> results;
    if (!object.Call(method,results,input.ToLua(L)) || results.empty() || !results[0].Push())
        return false;
    return lua_toboolean(L,-1)!=0;
}
} // namespace

LuaObject MauiEvent::ToLua(lua_State* L) const {
    if (!L) return {};
    MAUI_RegisterEventTypes();
    Stack restore{L};
    lua_createtable(L,0,16);
    EnumField(L,"Type",type);
    auto number=[L](const char* key,float value) {
        lua_pushnumber(L,value);
        lua_setfield(L,-2,key);
    };
    auto integer=[L](const char* key,int value) {
        lua_pushinteger(L,value);
        lua_setfield(L,-2,key);
    };
    number("IdleTime",idleTime);
    number("MouseX",x);
    number("MouseY",y);
    integer("WheelRotation",wheelRotation);
    integer("WheelDelta",wheelDelta);
    integer("KeyCode",keyCode);
    integer("RawKeyCode",rawKeyCode);
    static constexpr const char* keys[]{"Shift","Ctrl","Alt","Left","Middle","Right",
        "LeftShoulder","RightShoulder","LeftTrigger","RightTrigger","A"};
    lua_newtable(L);
    for (unsigned i=0;i<std::size(keys);++i) {
        if (!(modifiers&(1u<<i))) continue;
        lua_pushboolean(L,1);
        lua_setfield(L,-2,keys[i]);
    }
    lua_setfield(L,-2,"Modifiers");
    EnumField(L,"JoystickAxis",axis);
    number("JoystickX",joystickX);
    number("JoystickY",joystickY);
    number("JoystickTrigger",trigger);
    EnumField(L,"JoystickButton",button);
    if (auto* target=control.Get();target && target->Table().PushArgument(L).State())
        lua_setfield(L,-2,"Control");
    return LuaObject(L,-1);
}

bool HandleMauiEvent(CScriptObject& object,const MauiEvent& event,bool repeater) {
    // A repeater can discard the control. Keep a weak link across both
    // callbacks and consume input only according to HandleEvent's result.
    ScopedWeakPtr<CScriptObject> live(&object);
    if (repeater) Invoke(object,"HandleRepeaterEvent",event);
    return live.Get() && Invoke(*live.Get(),"HandleEvent",event);
}
} // namespace Moho
