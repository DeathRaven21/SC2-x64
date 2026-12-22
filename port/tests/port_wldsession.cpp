#include "wlddriver_native.h"
#include "WldSession.h"
#include "GameRulesImpl.h"
#include "LocalSessionLaunch.h"
#include "LuaTable.h"
#include "ReplayFile.h"
#include "UIConsole.h"
#include "UIState.h"
#include "SimConsoleCommands.h"
#include "WldMap.h"
#include "WldTerrainRes.h"
#include "WldUIProvider.h"
#include "wldsession_fixture.h"
extern "C" {
#include <lua.h>
}

namespace wldsession {
using namespace Moho;
struct Buffer : gpg::Stream {
    char data[2048]{};
    Buffer() {
        mWriteStart=mWritePos=data;
        mWriteEnd=data+sizeof(data);
    }
    void Verify() {
        mReadStart=mReadPos=data;
        mReadEnd=mWritePos;
        ReplayHeader header;
        Check(ReadReplayHeader(*this,header));
        Check(header.mName=="scenario" && header.mInfo->mCommandSources.size()==1);
        Check(header.mInfo->mCommandSources.front().mName=="local");
    }
};
struct Clients : CClientManagerImpl {
    Clients() : CClientManagerImpl(1,0,true) {}
    void SetEvents(IClientEvents* e) override { if (e) Log('E'); }
    void Poll() override { Log('k'); }
    void Ready() override { Log('Y'); }
    bool EveryoneReady() const override { return wldsession::EveryoneReady(); }
    bool CheckTimeouts() override { Log('!');return false; }
};

struct Driver : IWldSessionDriver {
    SimDriverStart start;
    WldSessionLoad& world;
    Driver(SimDriverStart s,WldSessionLoad& w,const SessionRestartData& restart)
        : start(std::move(s)),world(w) {
        Check(!start.commandSource && start.launch->mMap && start.launch->mUnknown6c=="de");
        Check(world.rules && world.map->mProps && world.script && world.map->mTerrain);
        Check(start.launch->mMap.get()!=&world.map->mTerrain->Map());
        Check(start.launch->mMap->Width()==8 && start.launch->mMap->Height()==12);
        Check(bool(start.replay)==restart.createReplay);
        Check(restart.replay==Replay() && restart.restrictSpeed==NoRestart());
        if (start.replay) static_cast<Buffer&>(*start.replay).Verify();
        Installed(bool(start.replay),bool(restart.info));
    }
    ~Driver() override { Check(!world.script && !world.map && !world.rules);Log('z'); }
    IClientManager& Clients() override { return *start.clients; }
    void Poll() override { Log('p'); }
    void Release() override { Log('B'); }
    bool FramePending() override { return Pending(); }
    void ReceiveFrame() override { Receive(); }
    void Advance(float elapsed) override { wldsession::Advance(elapsed); }
    void Shutdown() override { wldsession::Shutdown(); }
    void DestroyPlayer() override { Check(bool(world.script));Log('v'); }
};
struct Loader : IWldSessionLoader {
    void Activate() override { Log('A'); }
    void Prefetch(const char*,const std::string&,bool) override { std::abort(); }
    void Request(const char* name,const std::string& mods) override {
        Check(mods.size()==2);
        LoaderRequest(name);
    }
    bool Ready() const override { return wldsession::Ready(); }
    WldSessionLoad Take() override {
        Loaded();
        WldSessionLoad out;
        if (Fail()) return out;
        out.script=std::make_unique<ScriptState>();
        Check(!out.script->Run(script,"@loaded"));
        out.rules=std::make_unique<RRuleGameRulesImpl>();
        out.map=std::make_unique<CWldMap>();
        out.map->mProps=std::make_shared<CWldProps>();
        out.map->mTerrain=CWldTerrainRes::Create();
        out.map->mTerrain->SetMap(std::make_unique<STIMap>(8,12));
        return out;
    }
    void Update() override { wldsession::Update(); }
    void Shutdown() override {}
};

struct Native : IWldUIProvider {
    Console registry;
    SimConsoleContext view;
    UIConsole ui{registry,view};
    ScriptState user;
    UIState menu{ui,registry,user.Get()};
    LuaInitGroups groups;
    WldUIBindings bindings{groups};
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    SessionExit exit{phase};
    Loader loader;
    bool present=false;
    WldSession session{phase,queue,loader,exit,[](SimDriverStart start,WldSessionLoad& world,
                                                const SessionRestartData& restart) {
        return std::make_unique<Driver>(std::move(start),world,restart);
    }};
    Native() {
        Check(!user.Run(script,"@user"));
        menu.reset=[&](lua_State* L) {
            if (!L) Log('c');
            else if (ui.state==UIS_frontend) Log('m');
            else { Log(L==user.Get()?'G':'U');present=true; }
            return false;
        };
        session.BindUI(menu,user.Get(),bindings);
        session.ui.provider=[&] { return present?this:nullptr; };
        session.ui.attach=[] { Log('a'); };
        session.ui.sampleMemory=[] { Log('M'); };
        session.detach=[] { Log('d'); };
        session.resetProvider=[&] { Log('r');present=false; };
        session.beginFrame=[] { Log('<'); };
        session.endFrame=[] { Log('>'); };
        session.skipInterface=Skip;
        session.savePreferences=[] { if (Save()) Log('V'); };
        session.record=[](const std::string& name)->std::unique_ptr<gpg::Stream> {
            Check(name=="<LOC Engine0030>LastGame");
            Log('h');
            return RecordOK()?std::make_unique<Buffer>():nullptr;
        };
        exit.close=[](bool sync) { Check(sync);if (!Fail()) Log('x'); };
    }
    void StartLoadingDialog(const std::string& name) override { Check(name=="scenario");Log('D'); }
    void UpdateLoadingDialog(float) override { std::abort(); }
    bool StopLoadingDialog() override { std::abort(); }
    void StartWaitingDialog() override { Log('w'); }
    void UpdateWaitingDialog(float) override { std::abort(); }
    void StopWaitingDialog() override { Log('b'); }
    void PrefetchTextures() override { Log('P'); }
    bool TexturesReady() const override { Log('t');return true; }
    void CreateGameInterface(bool replay) override { Log(replay?'R':'g'); }
    void OnStart() override { Log('S'); }
    void DestroyGameInterface() override { Log('K');if (RemoveOnDestroy()) present=false; }
    void CreateNewUI() override { Log('N'); }
    void PostNewUIInit() override { Log('I'); }
    U Phase() { return phase.phase; }
    bool HasLaunch() { return queue.Pending()!=nullptr; }
    void Launch() {
        auto* L=user.Get();
        lua_getglobal(L,"setup");
        LuaObject setup(L,-1);
        lua_pop(L,1);
        auto launch=CreateLocalSessionLaunch(setup);
        launch->mFlag24=Record();
        launch->mReplay=Replay();
        launch->mFlag26=NoRestart();
        queue.Begin(std::move(launch));
    }
    void Step() {
        if (Phase()==1) {
            Begin();
            queue.Pending()->mClients=std::make_unique<Clients>();
        }
        Check(session.Update(.125f));
    }
    void Resume() { phase.ResumePreparation(); }
    void ExitWhenPlaying() { phase.pendingExit=true; }
    void Restart() { phase.RequestRestart(); }
    void Exit() { phase.phase=13; }
    void Stop() { session.Shutdown(); }
    bool Failed() { return exit.Pending(); }
    void Finish() {
        Check(!session.Driver() && !session.World().script && !present && !lua_gettop(user.Get()));
        Check(menu.Active()==user.Get() && !phase.pendingExit && !phase.canRestart);
        queue.Take().reset();
        if (exit.Pending()) exit.Apply();
    }
};
} // namespace wldsession

int main(int argc,char** argv) {
    wlddriver::Integration();
    return wldsession::Run<wldsession::Native>(argc,argv);
}
