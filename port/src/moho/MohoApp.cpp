#include "MohoApp.h"
#include "GridLine.h"
#include "ResourceManager.h"
#include "gpg/Time.h"
#include <exception>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
constexpr float NoDeadline=std::numeric_limits<float>::infinity();
}

std::int64_t MohoAppHost::Ticks() { return gpg::time::GetTicks(); }

std::unique_ptr<MohoApp> MohoApp::Create(MohoAppHost& host) {
    host.CheckGuiVersion(2,4,false);
    return std::unique_ptr<MohoApp>(new MohoApp(host));
}

MohoApp::MohoApp(MohoAppHost& host) : mHost(host) { host.ConstructGuiApp(); }
MohoApp::~MohoApp() { mHost.DestroyGuiApp(); }

MohoAppLoop::MohoAppLoop(MohoAppHost& host,Console& console,AppWindowServices& windows,
                         ResourceManager& resources,AffinityCalls affinity,MessageWaitCalls wait)
    : mHost(host),mWindows(windows),mResources(resources),mAffinity(affinity),mWaitCalls(wait),
      mPrevious(host.Ticks()),mDeadline(NoDeadline),
      mExit(console,"exit","Exit the application.",[this](const ConsoleArgs&) { ExitMainLoop(); }) {}

MohoAppLoop::~MohoAppLoop() { StopGui(); }

MessageWaitSet& MohoAppLoop::WaitSet() {
    if (!mWait) mWait.emplace(mWaitCalls);
    return *mWait;
}

CTaskStage& MohoAppLoop::BeforeEvents() {
    if (!mBefore) mBefore.emplace();
    return *mBefore;
}

CTaskStage& MohoAppLoop::AfterFrame() {
    if (!mAfter) mAfter.emplace();
    return *mAfter;
}

bool MohoAppLoop::ConsumeSystemKey(int code,unsigned message,unsigned key) const {
    return code==0 && mLauncher && mLauncher->BlockSystemKeys() &&
           (message==0x100 || message==0x101) && (key==0x5b || key==0x5c);
}

bool MohoAppLoop::SupportedPlatform() const {
    unsigned platform=0;
    return !mHost.QueryPlatform(platform) || platform!=1;
}

double MohoAppLoop::Elapsed(std::int64_t now) const {
    const auto ticks=std::uint64_t(now)-std::uint64_t(mPrevious);
    return gpg::time::TicksToMilliseconds(std::int64_t(ticks));
}

void MohoAppLoop::RequestWake(float milliseconds) {
    if (milliseconds<0) {
        mDeadline=0;
        return;
    }
    const double when=Elapsed(mHost.Ticks())+milliseconds;
    if (mDeadline>when) mDeadline=float(when);
}

unsigned MohoAppLoop::TakeTimeout() {
    const auto now=mHost.Ticks();
    const auto remaining=mDeadline-Elapsed(now);
    mPrevious=now;
    mDeadline=NoDeadline;
    if (remaining<0) return 0;
    if (float(remaining)>4294967296.f) return ~0u;
    return unsigned(FloorToInt(float(remaining)));
}

void MohoAppLoop::DrainEvents() {
    bool idle=true;
    for (;;) {
        if (mHost.Pending()) {
            mHost.Dispatch();
            idle=true;
        } else if (idle) {
            idle=mHost.ProcessIdle();
        } else {
            break;
        }
    }
}

void MohoAppLoop::Run(AppLauncher* launcher) {
    if (!launcher) return;
    if (mLauncher || mApp) throw std::logic_error("application loop already active");
    mLauncher=launcher;
    mInput=mHost.BeginInput();
    if (!mHost.StartGui()) {
        // Avoid dereferencing the original's null global on GUI failure.
        StopGui();
        mLauncher=nullptr;
        return;
    }
    mApp=MohoApp::Create(mHost);
    mApp->OnInit();
    if (!SupportedPlatform()) {
        mWindows.Message("Old OS Version",
            "This application requires Windows NT, 2000, XP, or newer, to operate.\n"
            "Windows 95, 98, and ME are not supported.");
        mLauncher=nullptr;
        return;
    }
    try {
        PinCurrentThread(true,mAffinity);
        mHost.InitializeControls();
        mHost.InitializeCom();
        mHost.InitializeSymbols();
        mHost.InitializeExceptions();
        mPrevious=mHost.Ticks();
        if (!launcher->Initialize()) mHost.RequestExit(1);
        mApp->SetExitOnFrameDelete(true);
        mApp->StartMainLoop();
        mHost.FloatControl(0x20000,0x30000);
        for (;;) {
            mHost.SleepAlertable(0);
            BeforeEvents().Tick();
            DrainEvents();
            if (!mApp->Running()) break;
            launcher->Frame();
            AfterFrame().Tick();
            const auto timeout=TakeTimeout();
            WaitSet().Wait(timeout);
        }
    } catch (const std::exception&) {
        // 0x14e533c is a catch by reference to std::exception.
    }
    Shutdown();
}

void MohoAppLoop::StopGui() {
    if (mApp) {
        mHost.StopGui();
        mApp.reset();
    }
    if (mInput) {
        mHost.EndInput();
        mInput=false;
    }
}

void MohoAppLoop::Shutdown() {
    mLauncher->Shutdown();
    mHost.ShutdownManagedWindows();
    mHost.ShutdownSymbols();
    if (mApp) {
        DrainEvents();
        mHost.OnExit();
    }
    StopGui();
    mResources.Shutdown();
    mLauncher=nullptr;
}

} // namespace Moho
