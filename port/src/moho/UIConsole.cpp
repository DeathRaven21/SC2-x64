#include "UIConsole.h"
#include "UIManager.h"
#include "Localization.h"
#include "LuaBinder.h"
#include "MauiFrame.h"
#include "UserFrame.h"
#include "UserWorldInput.h"
#include "gpg/Str.h"
#include <cstdlib>
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "SimConsoleCommands.h"
#include "UserCommandMode.h"

namespace Moho {
namespace {
constexpr auto ui="/lua/ui/uimain.lua";
constexpr auto util="/lua/ui/uiutil.lua";

// The menu and the player view can use different VMs. A controller's
// active VM stays paired with its own frame slots through a UI reset.
lua_State* FrameState(const UIConsole& ui,lua_State* fallback) {
    if (auto* m=CUIManager::Current()) return m->Frame(0)?m->State():nullptr;
    return !ui.frames.empty() && ui.frames[0]?fallback:nullptr;
}

void Invoke(lua_State* L,const char* path,const char* method,const char* value=nullptr) {
    if (!L) return;
    auto fn=LuaImportedField(L,path,method);
    if (!fn.Push()) return;
    if (value) lua_pushstring(L,value);
    if (LuaCallback(L,value?1:0,0,method)) {
        const char* text=lua_tostring(L,-1);
        LuaRuntimeError error(text?text:method);
        lua_pop(L,1);
        throw error;
    }
}
} // namespace

bool ShowEscapeDialog(lua_State* L) {
    if (!L) return false;
    try {
        auto fn=LuaImportedField(L,ui,"ShowEscapeDialog");
        if (!fn.Push()) return false;
        lua_pushboolean(L,false);
        if (!LuaCallback(L,1,0,"ShowEscapeDialog")) return true;
        lua_pop(L,1);
        return false;
    } catch (const LuaRuntimeError&) { return false; }                         // 0xa3b85b
}

bool UpdateDisconnectDialog(lua_State* L) {
    if (!L) return false;
    try {
        Invoke(L,ui,"UpdateDisconnectDialog");
        return true;
    } catch (const LuaRuntimeError&) { return false; }                         // 0xa3b9ca
}

UIConsole::UIConsole(Console& registry,SimConsoleContext& view)
    : mView(view),
      mSetSkin(registry,"UI_SetSkin","Sets a new skin",
               [&view](const ConsoleArgs& args) {                              // 0xa333c0
                   if (args.size()>1) Invoke(view.lua,util,"SetCurrentSkin",args[1].c_str());
               }),
      mRotateSkin(registry,"UI_RotateSkin","Cycles through all available skins",
                  [&view](const ConsoleArgs& args) {                           // 0xa33560
                      Invoke(view.lua,util,"RotateSkin",args.size()>1?args[1].c_str():"+");
                  }),
      mRotateLayout(registry,"UI_RotateLayout","Cycles through all available layouts",
                    [&view](const ConsoleArgs& args) {                         // 0xa33760
                        Invoke(view.lua,util,"RotateLayout",args.size()>1?args[1].c_str():"+");
                    }),
      mQuit(registry,"UI_Quit","Drives quit behavior of the game depending on the state of the UI",
            [&view](const ConsoleArgs&) { ShowEscapeDialog(view.lua); }),      // 0xa33960
      mEscape(registry,"UI_HandleEscape","Handle escape in a contextually sensitive manner",
              [&view](const ConsoleArgs&) {                                    // 0xa33970
                  auto mode=GetUserCommandMode(view.lua);
                  if (mode.name.empty()) ShowEscapeDialog(view.lua);
                  else EndUserCommandMode(view.lua);
              }),
      mToggle(registry,"UI_ToggleGamePanels",
              "Hide/show the UI panels in game, and expands the world view to fill the screen when panels are hidden.",
              [&view](const ConsoleArgs&) {                                    // 0xa339d0
                  Invoke(view.lua,"/lua/ui/game/gamemain.lua","HideGameUI");
              }),
      mSecond(registry,"UI_CreateHead1Map","Destroys anything on head 1 and shows a full screen map in its place",
              [&view](const ConsoleArgs&) {                                    // 0xa33e40
                  Invoke(view.lua,"/lua/ui/game/multihead.lua","CreateSecondView");
              }),
      mFocus(registry,"SetFocusArmy","Pass in army index or -1",
             [&view](const ConsoleArgs& args) {                                // 0xa33fb0
                 if (args.size()!=2)
                     ConsolePrint("syntax: %s <zero based army index or -1>",args[0].c_str());
                 else if (!view.session) ConsolePrint("%s",LOC(view.lua,"<LOC _No_session>").c_str());
                 else if (view.world && view.world->selection.debugAllowed)
                     view.world->RequestFocusArmy(std::atoi(args[1].c_str()));
             }),
      mStats(registry,"ShowStats","Show engine statistics",
             [this](const ConsoleArgs& args) {                                 // 0xa340f0
                 if (auto* L=FrameState(*this,mView.lua))
                     Invoke(L,"/lua/system/debug/EngineStats.lua","Toggle",
                            args.size()>1?args[1].c_str():"all");
             }),
      mArmyStats(registry,"ShowArmyStats","Show engine statistics",
                 [this](const ConsoleArgs& args) { ShowArmyStats(args); }),
      mLua(registry,"UI_Lua","Run lua code in the appropriate UI lua state.",
           [&view](const ConsoleArgs& args) {                                  // 0xa34520
               auto* manager=CUIManager::Current();
               auto* L=manager?manager->State():view.lua;
               if (!L || args.size()<2) return;
               std::string code=args[1];
               for (std::size_t i=2;i<args.size();++i) {
                   code+=' ';
                   code+=args[i];
               }
               TryLuaChunk(L,code.c_str());
           }),
      mRename(registry,"RenameUnit","Give selected unit a custom name, or with no parameters print name",
              [this](const ConsoleArgs& args) { Rename(args,false); }),        // 0xa34690
      mShowRename(registry,"UI_ShowRenameDialog","Display the rename unit dialog during a game",
                  [this](const ConsoleArgs& args) { Rename(args,true); }),     // 0xa34a40
      mDump(registry,"UI_DumpControls","Dumps information about all controls to current log target.",
            [this](const ConsoleArgs&) {                                       // 0xa34ca0
                if (auto* manager=CUIManager::Current()) {
                    for (auto& frame:manager->Frames()) if (frame) frame->DumpTree();
                } else for (auto& frame:frames) if (frame) frame->DumpTree();
            }),
      mDumpAt(registry,"UI_DumpControlsUnderCursor","Dumps all controls under the cursor to the debug log",
              [this](const ConsoleArgs&) {                                    // 0xa34d00
                  if (dumpUnderCursor) dumpUnderCursor();
              }),
      mScaleStep(registry,"ren_ScaleStep",
                 "The scale at which to increment or decrement the scale of the selected object when using the scale hotkeys.",
                 scaleStep),                                                  // 0x108ab50
      mCostume(registry,"ApplyCostumeSet","debug function to apply costumes",
               [this](const ConsoleArgs& args) { ApplyCostumeSet(args); }),
      mPause(registry,"TogglePauseNoUI","debug function to apply costumes",
             [this](const ConsoleArgs&) {                                      // 0xa35430
                 auto& view=mSession?mSession->view:mView;
                 if (!view.session || !view.world) return;
                 if (view.world->pad.BlocksCancel()) view.world->RequestResume();
                 else view.world->RequestPause();
             }),
      mTexture(registry,"dbg_SetTextureSetByName","",
               [this](const ConsoleArgs& args) { SetTextureSetByName(args); }),
      mVisibility(registry,"dbg_SetMeshVisible","",
                  [this](const ConsoleArgs& args) { SetMeshVisible(args); }),
      mSkeleton(registry,"dbg_DumpSkeletonInfo","",
                [this](const ConsoleArgs&) { DumpSkeletonInfo(); }) {}

void UIConsole::ApplyCostumeSet(const ConsoleArgs& args) {                     // 0xa35260
    auto& view=mSession?mSession->view:mView;
    if (!view.session || !view.world || !view.lua || args.size()<2) return;
    auto* L=view.lua;
    lua_newtable(L);
    lua_newtable(L);
    lua_pushstring(L,args[1].c_str());
    lua_rawseti(L,-2,1);
    lua_setfield(L,-2,"CostumeSets");
    lua_pushliteral(L,"Dynamic");lua_setfield(L,-2,"Layer");
    lua_pushboolean(L,1);lua_setfield(L,-2,"ClearLayer");
    lua_pushboolean(L,1);lua_setfield(L,-2,"Apply");
    SUnitCommand order(UNITCOMMAND_SetCostume);
    order.mData=LuaObject(L,-1);
    lua_pop(L,1);
    auto selected=view.world->CurrentSelection();
    view.world->Orders().Issue(selected,order,false,true);
}

void UIConsole::ShowArmyStats(const ConsoleArgs& args) {                       // 0xa34350
    auto* L=FrameState(*this,mView.lua);
    if (!L || !mView.session) return;
    const auto* player=mView.frames ? &mView.frames->Player() :
                       mView.world ? mView.world->Orders().player : nullptr;
    auto* army=player ? player->Army(mView.army) : nullptr;
    if (!army) return;
    int index=args.size()>1 ? std::atoi(args[1].c_str()) : int(army->mConstant.mIndex);
    auto fn=LuaImportedField(L,"/lua/system/debug/ArmyStats.lua","Show");
    if (!fn.Push()) return;
    lua_pushnumber(L,float(index));                                            // 0xa35f30
    lua_pushstring(L,args.size()>2?args[2].c_str():"all");
    if (LuaCallback(L,2,0,"Show")) {
        const char* text=lua_tostring(L,-1);
        LuaRuntimeError error(text?text:"Show");
        lua_pop(L,1);
        throw error;
    }
}

void UIConsole::Rename(const ConsoleArgs& args,bool dialog) {
    auto message=[this](const char* key) { ConsolePrint("%s",LOC(mView.lua,key).c_str()); };
    if (!mView.session) return message("<LOC _No_session>");
    UserEntity* selected=nullptr;
    for (auto& entry:mView.selected) {
        auto* entity=entry.second.Get();
        if (!entity) continue;
        if (selected) return message(dialog ?
            "<LOC Engine0025>You may only name one unit at a time, please limit your selection to one unit." :
            "<LOC Engine0022>Naming a unit requires you only have one unit selected.");
        selected=entity;
    }
    auto* unit=dynamic_cast<UserUnit*>(selected);
    if (!unit) return message(dialog ? "<LOC Engine0024>You must have a unit selected to rename." :
                                       "<LOC Engine0021>You must have a unit selected to name it.");
    const auto& name=unit->mUnitVariable.mUnknown78[0];
    if (dialog) {
        if (state==3) {                                                       // 0xa3d880
            try { Invoke(mView.lua,"/lua/ui/game/rename.lua","ShowRenameDialog",name.c_str()); }
            catch (const LuaRuntimeError&) {}                                 // 0xa3d9dc
        }
    } else if (args.size()==1) {
        if (name.empty()) message("<LOC Engine0023>Unit has no custom name");
        else ConsolePrint("Unit name: %s",name.c_str());
    } else if (mView.world) {
        std::string text;
        for (std::size_t i=1;i<args.size();++i) {
            text+=args[i];
            text+=' ';
        }
        auto value=gpg::STR_Trim(text.c_str());
        mView.world->Orders().driver.UnitCommand(unit->mId,"CustomName",value.c_str());
    }
}
} // namespace Moho
