#pragma once
#include "SessionExit.h"
#include "SessionLaunch.h"
#include "SimDriverRuntime.h"
#include "WldClientEvents.h"
#include "WldSessionLoader.h"
#include "WldSessionUI.h"

namespace Moho {
class WldUIBindings;
struct UserFrameServices;
namespace draw { class SceneLights; class GroundDecalPass; }

// The driver retains its clients until the player has consumed all final
// frames. Implementations must release borrowed map and script references
// before DestroyPlayer returns.
struct IWldSessionDriver {
    virtual ~IWldSessionDriver()=default;
    virtual IClientManager& Clients()=0;
    virtual void Poll()=0;
    virtual void Release()=0;
    virtual bool FramePending()=0;
    virtual void ReceiveFrame()=0;
    virtual void Advance(float elapsed)=0;
    virtual void Shutdown()=0;
    virtual void DestroyPlayer()=0;
    virtual UserFrameServices* FrameServices() { return nullptr; }
};

class WldSession {
public:
    using DriverFactory=std::function<std::unique_ptr<IWldSessionDriver>(
        SimDriverStart,WldSessionLoad&,const SessionRestartData&)>;
    using Recording=std::function<std::unique_ptr<gpg::Stream>(const std::string&)>;

    WldSession(SessionPhase&,SessionLaunchQueue&,IWldSessionLoader&,SessionExit&,DriverFactory);
    ~WldSession();
    WldSession(const WldSession&)=delete;
    WldSession& operator=(const WldSession&)=delete;
    bool Update(float elapsed);                                               // 0xa82280
    void Shutdown();                                                          // 0xa81fd0
    void ReturnToMenu();                                                      // 0xa82150
    IWldSessionDriver* Driver() const { return mDriver.get(); }
    WldSessionLoad& World() { return mWorld; }
    const SessionRestartData& Restart() const { return mRestart; }

    // UI and platform collaborators are borrowed from the shell. The UI
    // root and the loaded player script are distinct, even in a local game.
    void BindUI(UIState&,lua_State* user,WldUIBindings&);
    WldSessionUI ui;
    CWldUiInterface events;
    Recording record;
    std::function<void()> savePreferences;                                    // 0xacaa50
    std::function<void()> beginFrame,endFrame;
    std::function<void()> detach,resetProvider;
    std::function<bool()> skipInterface;
    draw::SceneLights* lights=nullptr;
    draw::GroundDecalPass* decals=nullptr;

private:
    void Preload();                                                           // 0xa813c0
    bool Loading();                                                           // 0xa81520
    void Initialize();                                                        // 0xa818f0
    void Playing(float elapsed);                                              // 0xa81f10
    SessionPhase& mPhase;
    SessionLaunchQueue& mQueue;
    IWldSessionLoader& mLoader;
    SessionExit& mExit;
    DriverFactory mCreate;
    UIState* mMenu=nullptr;
    lua_State* mUser=nullptr;
    WldSessionLoad mWorld;
    SessionRestartData mRestart;
    std::unique_ptr<IWldSessionDriver> mDriver;
};
} // namespace Moho
