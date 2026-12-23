#pragma once
#include "../src/moho/CommandLine.h"
#include "../src/moho/Console.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/Localization.h"
#include "../src/moho/LuaGameLibraries.h"
#include "../src/moho/LuaTask.h"
#include "../src/moho/MauiBitmapLua.h"
#include "../src/moho/MauiBorderLua.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/MauiCursorLua.h"
#include "../src/moho/MauiDraggerLua.h"
#include "../src/moho/MauiEditLua.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiGroup.h"
#include "../src/moho/MauiInputCapture.h"
#include "../src/moho/MauiInputLua.h"
#include "../src/moho/MauiItemList.h"
#include "../src/moho/MauiMovie.h"
#include "../src/moho/MauiScrollbar.h"
#include "../src/moho/MauiText.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UIFrameLua.h"
#include "../src/moho/UIState.h"
#include "../src/moho/UserPrefsLua.h"
#include <memory>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace stocksplash {
using namespace Moho;

// Only the first entry into the PC front end has a splash state. The
// supplied splash module owns the movie list, rating checks and skip rules.
class Opening {
    ScriptState vm;
    lua_State* L=vm.Get();
    CommandLine command{0,nullptr};
    UserPrefsLua prefs;
    CTaskStage threads;
    std::unique_ptr<MauiControlLua> controls;
    std::unique_ptr<MauiDraggerLua> draggers;
    MauiCursorHost pointer;
    std::unique_ptr<MauiCursorLua> cursors;
    UIConsole& console=UIConsole::Get();
    SessionPhase phase;
    UIFrameLua roots{console,phase};
    UIState ui{console,Console::Get(),L};
    std::shared_ptr<CMauiFrame> frame;
    int previous=console.state;
    bool ready=false;

    void Run(const char* text) {
        if (vm.Run(text,"@startup")) {
            auto* msg=lua_tostring(L,-1);
            throw std::runtime_error(msg?msg:"Opening script error");
        }
    }
public:
    static constexpr unsigned pass=8;
    Opening(CUserPrefs& profile,ID3DDeviceResources& resources):prefs(profile),pointer(resources) {}
    Opening(const Opening&)=delete;
    Opening& operator=(const Opening&)=delete;
    ~Opening() {
        if (!frame) return;
        for (auto* p=MAUI_InputCaptures().Current();p && p->mRootFrame==frame.get();
             p=MAUI_InputCaptures().Current()) MAUI_InputCaptures().Remove(p);
        frame->Destroy();
        console.frames.clear();
        console.state=previous;
    }
    void Start(MauiMovieHost& player,unsigned width,unsigned height) {
        if (frame || !console.frames.empty() || MAUI_InputCaptures().Any())
            throw std::runtime_error("Opening requires a fresh client");
        RegisterGameDataBindings(L);
        RegisterUserPlatform(L);
        LOC_RegisterLua(L);
        RegisterUILanguage(L);
        command.Register(L);
        prefs.Register(L);
        CLuaTask::Register(L,threads);
        Run("moho=moho or {}");
        controls=std::make_unique<MauiControlLua>(L);
        draggers=std::make_unique<MauiDraggerLua>(L);
        cursors=std::make_unique<MauiCursorLua>(L,pointer);
        MAUI_RegisterInputCoreMethods(L);
        MAUI_RegisterInputMethods(L);
        MAUI_RegisterFrameMethods(L);
        MAUI_RegisterGroupMethods(L);
        MAUI_RegisterBitmapMethods(L);
        MAUI_RegisterTextMethods(L);
        MAUI_RegisterEditMethods(L);
        MAUI_RegisterItemListMethods(L);
        MAUI_RegisterScrollbarMethods(L);
        MAUI_RegisterBorderMethods(L);
        MAUI_RegisterMovieMethods(L,&player);
        roots.Register(L);
        ui.Register(L);
        Run(R"lua(
            __language=__language or 'us'
            __diskwatch={}
            doscript('/lua/system/config.lua')
            doscript('/lua/system/import.lua')
            doscript('/lua/system/utils.lua')
            doscript('/lua/system/repr.lua')
            doscript('/lua/system/class.lua')
            doscript('/lua/system/trashbag.lua')
            doscript('/lua/system/Localization.lua')
            doscript('/lua/system/callback.lua')
            for _,methods in moho do ConvertCClassToLuaClass(methods) end
            WaitTicks=coroutine.yield
            local cursor=setmetatable({}, {__index=moho.cursor_methods})
            _c_CreateCursor(cursor,nil,false)
            SetCursor(cursor)
        )lua");
        frame=MAUI_CreateFrame(L);
        if (!frame) throw std::runtime_error("Startup MAUI frame");
        frame->mRenderPass=pass;
        frame->SetSize(width,height);
        console.frames.push_back(frame);
        ui.reset=[this](lua_State* active) {return active==L;};
        lua_pushlightuserdata(L,this);
        lua_pushcclosure(L,[](lua_State* state) {
            auto* opening=static_cast<Opening*>(lua_touserdata(state,lua_upvalueindex(1)));
            opening->ready=true;
            return 0;
        },1);
        lua_setglobal(L,"EngineStartFrontEndUI");
        if (!ui.StartSplashScreen()) throw std::runtime_error("Starting PC splash scripts");
    }
    bool Done() const { return ready; }
    bool VisiblePointer() const { return cursors->Current() && cursors->Current()->mVisible; }
    CMauiFrame& Root() const { return *frame; }
    CMauiMovie* Movie() const {
        for (auto* c=frame->Next(frame.get());c;c=c->Next(frame.get()))
            if (auto* viewer=dynamic_cast<CMauiMovie*>(c);viewer && !viewer->mDestroyed) return viewer;
        return nullptr;
    }
    void Tick(float seconds) {
        if (ready) return;
        threads.Tick();
        frame->OnFrame(seconds);
        if (!ready && !Movie()) throw std::runtime_error("Missing startup movie");
    }
};
} // namespace stocksplash
