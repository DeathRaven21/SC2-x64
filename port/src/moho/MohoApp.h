#pragma once
#include "AppWindow.h"
#include "Console.h"
#include "Task.h"
#include "MessageWait.h"
#include <memory>
#include <optional>

namespace Moho {

class ResourceManager;

struct AppLauncher {
    virtual ~AppLauncher()=default;
    virtual bool Initialize()=0;                                                // +0x0c
    virtual void Frame()=0;                                                     // +0x10
    virtual void Shutdown()=0;                                                  // +0x14
    virtual bool BlockSystemKeys() const=0;                                     // +0x18
};

// The host owns input routing and the GUI runtime. Only events supplied by
// that host can be consumed. RequestExit may return if the request failed.
struct MohoAppHost {
    virtual ~MohoAppHost()=default;
    virtual std::int64_t Ticks();
    virtual bool BeginInput()=0;
    virtual void EndInput()=0;
    virtual bool StartGui()=0;
    virtual void CheckGuiVersion(int major,int minor,bool debug)=0;
    virtual void ConstructGuiApp()=0;
    virtual void DestroyGuiApp()=0;
    virtual bool QueryPlatform(unsigned& platformId)=0;
    virtual void InitializeControls()=0;
    virtual void InitializeCom()=0;
    virtual void InitializeSymbols()=0;
    virtual void InitializeExceptions()=0;
    virtual void RequestExit(unsigned status)=0;
    virtual void FloatControl(unsigned value,unsigned mask)=0;
    virtual void SleepAlertable(unsigned milliseconds)=0;
    virtual bool Pending()=0;
    virtual void Dispatch()=0;
    virtual bool ProcessIdle()=0;
    virtual void ShutdownManagedWindows()=0;
    virtual void ShutdownSymbols()=0;
    virtual void OnExit()=0;
    virtual void StopGui()=0;
};

// The only changes to wxApp's vtable are OnInit and ExitMainLoop.
class MohoApp {
public:
    static std::unique_ptr<MohoApp> Create(MohoAppHost&);                       // 0x522f30
    ~MohoApp();                                                                 // 0x523000 / 0x523050
    MohoApp(const MohoApp&)=delete;
    MohoApp& operator=(const MohoApp&)=delete;
    bool OnInit() { return true; }                                              // 0x522ef0
    void StartMainLoop() { mRunning=true; }                                     // 0x522f00
    bool Running() const { return mRunning; }                                   // 0x522f10
    void ExitMainLoop() { mRunning=false; }                                     // 0x522f20
    bool ExitOnFrameDelete() const { return mExitOnFrameDelete; }
    void SetExitOnFrameDelete(bool on) { mExitOnFrameDelete=on; }
private:
    explicit MohoApp(MohoAppHost&);                                             // 0x522fb0
    MohoAppHost& mHost;
    bool mExitOnFrameDelete=false;                                              // +0x44
    bool mRunning=false;                                                        // +0x5c
};

// One owner per application. Dependencies, including the console used by
// the exit command, must outlive the loop.
class MohoAppLoop {
public:
    MohoAppLoop(MohoAppHost&,Console&,AppWindowServices&,ResourceManager&,
                AffinityCalls,MessageWaitCalls);
    ~MohoAppLoop();
    MohoApp* App() const { return mApp.get(); }                                 // 0x523090
    AppLauncher* Launcher() const { return mLauncher; }                          // 0x523490
    void ExitMainLoop() { if (mApp) mApp->ExitMainLoop(); }                      // 0x523480 / 0x523bb0
    bool ConsumeSystemKey(int code,unsigned message,unsigned key) const;          // 0x5230f0
    void Run(AppLauncher*);                                                     // 0x523150
    MessageWaitSet& WaitSet();                                                  // 0x5234a0
    CTaskStage& BeforeEvents();                                                 // 0x523500
    CTaskStage& AfterFrame();                                                   // 0x523570
    void RequestWake(float milliseconds);                                       // 0x5235e0
private:
    bool SupportedPlatform() const;                                             // 0x5230a0
    double Elapsed(std::int64_t now) const;
    unsigned TakeTimeout();                                                     // 0x5225f0 / 0x52337f
    void DrainEvents();
    void StopGui();
    void Shutdown();                                                            // 0x5233ee

    MohoAppHost& mHost;
    AppWindowServices& mWindows;
    ResourceManager& mResources;
    AffinityCalls mAffinity;
    MessageWaitCalls mWaitCalls;
    std::int64_t mPrevious;                                                     // 0x18cef88
    float mDeadline;                                                            // 0x18cef94
    CConFunc mExit;
    AppLauncher* mLauncher=nullptr;
    std::unique_ptr<MohoApp> mApp;
    bool mInput=false;
    std::optional<CTaskStage> mBefore,mAfter;
    std::optional<MessageWaitSet> mWait;
};

} // namespace Moho
