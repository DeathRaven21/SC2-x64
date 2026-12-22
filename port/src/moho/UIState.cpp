#include "UIState.h"
#include "UIConsole.h"
#include "Blueprint.h"
#include "UserUnit.h"
#include "LuaTransfer.h"
#include "gpg/MemBufferStream.h"
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
constexpr auto mainUI="/lua/ui/uimain.lua";
constexpr auto gameUI="/lua/ui/game/gamemain.lua";
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};
struct Modifiers { bool shift,control,alt; };

void Push(lua_State* L,int n) { lua_pushnumber(L,float(n)); }
void Push(lua_State* L,const char* text) { lua_pushstring(L,text); }
void Push(lua_State* L,const std::vector<std::string>& entries) {
    lua_createtable(L,int(entries.size()),0);
    int index=0;
    for (auto& text:entries) {
        lua_pushstring(L,text.c_str());
        lua_rawseti(L,-2,++index);
    }
}
void Push(lua_State* L,Modifiers keys) {
    lua_createtable(L,0,3);
    if (keys.shift) { lua_pushboolean(L,1);lua_setfield(L,-2,"Shift"); }
    if (keys.control) { lua_pushboolean(L,1);lua_setfield(L,-2,"Ctrl"); }
    if (keys.alt) { lua_pushboolean(L,1);lua_setfield(L,-2,"Alt"); }
}

template<class... Args>
bool Notify(lua_State* L,const char* path,const char* method,const Args&... args) {
    if (!L) return false;
    RestoreTop stack{L};
    try {
        auto fn=LuaImportedField(L,path,method);
        if (!fn.Push()) return false;
        (Push(L,args),...);
        return LuaCallback(L,sizeof...(args),0,method)==0;
    } catch (const LuaRuntimeError&) { return false; }
}

UIState& State(lua_State* L) { return *static_cast<UIState*>(LuaBindingContext(L)); }
int Matches(lua_State* L) {
    Push(L,State(L).console.Complete(lua_tostring(L,1)));
    return 1;
}
int Splash(lua_State* L) { State(L).StartSplashScreen();return 0; }
int FrontEnd(lua_State* L) { State(L).StartFrontEndUI();return 0; }
int CurrentState(lua_State* L) {
    auto state=static_cast<EUIState>(State(L).ui.state);
    auto ref=gpg::REF_Make(&state);                                           // 0xa4a3a0
    auto name=ref.mType->GetLexical(ref);
    lua_pushstring(L,name.c_str());
    return 1;
}
} // namespace

void RegisterUIState() {
    static constexpr gpg::REnumValue values[]={
        {UIS_none,"UIS_none"},{UIS_splash,"UIS_splash"},{UIS_frontend,"UIS_frontend"},
        {UIS_game,"UIS_game"},{UIS_lobby,"UIS_lobby"}
    };
    static detail::SerializedEnumInfo type(typeid(EUIState),"EUIState",".?AW4EUIState@Moho@@",
                                           "UIS_",values,sizeof(values)/sizeof(*values));
}

UIState::UIState(UIConsole& owner,Console& registry,lua_State* user)
    : ui(owner),console(registry),mUser(user),mActive(user) { RegisterUIState(); }

bool UIState::Begin(EUIState value,lua_State* L) {
    ui.state=value;
    mActive=L;
    return L && reset && reset(L);
}
bool UIState::SetupUI() const { return Notify(mActive,mainUI,"SetupUI"); }
bool UIState::StartSplashScreen() {
    return Begin(UIS_splash,mUser) && Notify(mUser,mainUI,"StartSplashScreen");
}
bool UIState::StartHostLobbyUI(const char* a,int b,const char* c,const char* d,const char* e) {
    return Begin(UIS_lobby,mUser) && Notify(mUser,mainUI,"StartHostLobbyUI",a,b,c,d,e);
}
bool UIState::StartJoinLobbyUI(const char* a,const char* b,const char* c) {
    return Begin(UIS_lobby,mUser) && Notify(mUser,mainUI,"StartJoinLobbyUI",a,b,c);
}
bool UIState::StartFrontEndUI() {
    return Begin(UIS_frontend,mUser) && Notify(mUser,mainUI,"StartFrontEndUI");
}
bool UIState::StartGameUI(lua_State* game) {
    return Begin(UIS_game,game) && Notify(game,mainUI,"StartGameUI");
}
void UIState::ShowDesyncDialog(int index,const std::vector<std::string>& names) const {
    Notify(mActive,mainUI,"ShowDesyncDialog",index,names);
}
void UIState::NoteGameSpeedChanged(int index,int speed) const {
    Notify(mActive,mainUI,"NoteGameSpeedChanged",int(unsigned(index)+1),speed);
}
void UIState::NoteGameOver() const { Notify(mActive,mainUI,"NoteGameOver"); }
bool UIState::IsInputLocked() const {
    if (!mActive) return false;
    try { return LuaImportedPredicate(mActive,"/lua/ui/game/worldview.lua","IsInputLocked"); }
    catch (const LuaRuntimeError&) { return false; }                            // 0xa3c098
}
void UIState::OnApplicationResize(int head,int width,int height) const {
    Notify(mActive,mainUI,"OnApplicationResize",head,width,height);
}
bool UIState::OnBeat() const { return Notify(mActive,gameUI,"OnBeat"); }

void UIState::ActivateChat(bool shift,bool control,bool alt) const {
    if (ui.state==UIS_game)
        Notify(mActive,"/lua/ui/game/chat.lua","ActivateChat",Modifiers{shift,control,alt});
}

void UIState::ReceiveChat(const char* sender,const gpg::MemBuffer<const char>& data) const {
    auto* L=mActive;
    if (!L) return;
    RestoreTop stack{L};
    try {
        gpg::MemBufferStream stream(data);
        auto message=LuaReadObject(stream,L);
        auto fn=LuaImportedField(L,gameUI,"ReceiveChat");
        if (!fn.Push()) return;
        lua_pushstring(L,sender);
        if (!message.PushArgument(L).State()) lua_pushnil(L);
        LuaCallback(L,2,0,"ReceiveChat");
    } catch (const LuaRuntimeError&) {}                                       // 0xa3dbd9
}

bool UIState::OnDetectAdjacencyBonus(const UserUnit& unit,const RBlueprint& bp) const {
    auto* L=mActive;
    if (!L) return false;
    RestoreTop stack{L};
    try {
        auto fn=LuaImportedField(L,gameUI,"OnDetectAdjacencyBonus");
        auto blueprint=bp.GetLuaObject(L);
        if (!fn.Push()) return false;
        if (!unit.Table().PushArgument(L).State()) lua_pushnil(L);
        if (!blueprint.PushArgument(L).State()) lua_pushnil(L);
        if (LuaCallback(L,2,1,"OnDetectAdjacencyBonus")) return false;
        return lua_toboolean(L,-1)!=0;
    } catch (const LuaRuntimeError&) { return false; }                         // 0xa3e08d
}

const LuaBinding UIState::bindings[4]={
    {"ConTextMatches","strings ContextMatches(string)",Matches},
    {"EngineStartSplashScreens","EngineStartSplashScreens() - kill current UI and start splash screens",Splash},
    {"EngineStartFrontEndUI","EngineStartFrontEndUI() - kill current UI and start main menu from top",FrontEnd},
    {"GetCurrentUIState","state GetCurrentUIState() - returns 'splash', 'frontend' or 'game' depending on the current state of the ui",CurrentState}
};

UIStateBindings::UIStateBindings(LuaInitGroups& groups,UIState& state)
    : mMatches(groups.user,UIState::bindings[0],"<global>",nullptr,&state),
      mSplash(groups.user,UIState::bindings[1],"<global>",nullptr,&state),
      mFrontEnd(groups.user,UIState::bindings[2],"<global>",nullptr,&state),
      mState(groups.user,UIState::bindings[3],"<global>",nullptr,&state) {}

void UIState::Register(lua_State* L) { RegisterLuaBindings(L,bindings,4,this); }

} // namespace Moho
