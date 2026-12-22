#pragma once
#include "LuaBinder.h"
#include "gpg/MemBuffer.h"
#include <functional>
#include <string>
#include <vector>

namespace Moho {
class Console;
class UIConsole;
class UserUnit;
class RBlueprint;

enum EUIState : int { UIS_none,UIS_splash,UIS_frontend,UIS_game,UIS_lobby };
void RegisterUIState();                                                       // 0xa3aa90

// The shell uses its own Lua state for menus. Starting the game supplies
// the player state, which receives subsequent UI notifications.
class UIState {
public:
    UIState(UIConsole&,Console&,lua_State* user);
    UIConsole& ui;
    Console& console;
    lua_State* Active() const { return mActive; }
    std::function<bool(lua_State*)> reset;                                    // controller +0x08

    bool SetupUI() const;                                                     // 0xa3adc0
    bool StartSplashScreen();                                                 // 0xa3af40
    bool StartHostLobbyUI(const char*,int,const char*,const char*,const char*); // 0xa3b0d0
    bool StartJoinLobbyUI(const char*,const char*,const char*);                 // 0xa3b270
    // Detach the borrowed player state before its owner closes the VM.
    void ReleaseGameUI() {
        if (reset) reset(nullptr);
        mActive=mUser;
    }
    bool StartFrontEndUI();                                                   // 0xa3b400
    bool StartGameUI(lua_State* game);                                        // 0xa3b590
    void ShowDesyncDialog(int,const std::vector<std::string>&) const;          // 0xa3b9f0
    void NoteGameSpeedChanged(int index,int speed) const;                      // 0xa3bc90
    void NoteGameOver() const;                                                // 0xa3bdf0
    bool IsInputLocked() const;                                               // 0xa3bf50
    void OnApplicationResize(int,int,int) const;                              // 0xa3c0c0
    bool OnBeat() const;                                                      // 0xa3c430
    void ActivateChat(bool shift,bool control,bool alt) const;                 // 0xa3d660

    void ReceiveChat(const char* sender,const gpg::MemBuffer<const char>& data) const; // 0xa3d9f0
    bool OnDetectAdjacencyBonus(const UserUnit&,const RBlueprint&) const;       // 0xa3dec0

    static const LuaBinding bindings[4];
    void Register(lua_State*);
private:
    bool Begin(EUIState,lua_State*);
    lua_State *mUser,*mActive;
};

struct UIStateBindings {
    UIStateBindings(LuaInitGroups&,UIState&);
private:
    CScrLuaBinder mMatches,mSplash,mFrontEnd,mState;
};

} // namespace Moho
