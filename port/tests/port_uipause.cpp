#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/SimSaveDriver.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/UserWorldInput.h"
#include "uipause_fixture.h"

namespace uipause {
using namespace Moho;
static std::int64_t Clock() { return 3072; }
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Observer final : Listener<bool> {
    U id;
    explicit Observer(U i) : id(i) {}
    void OnEvent(bool paused) override { Notify(id,paused); }
};
struct Native final : CClientManagerImpl {
    CMarshaller send{*this};
    CSimDriver driver{send,Clock};
    Sim sim;
    SimSaveDriver local{driver,sim,Clock};
    UserCommandDB db{0};
    Rules rules;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserWorldView world{orders};
    WorldOrderServices services;
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } control;
    UserWorldInput input{world,services,control};
    std::unique_ptr<UserFrameReceiver> receiver;
    Console registry;
    UIConsole ui{registry,view};
    U signals=0;
    Observer first{1},second{2};

    void Broadcast(const CMessage& msg) override { Packet(msg.Data(),msg.Size()); }
    explicit Native(Plan p) : CClientManagerImpl(0,0,false) {
        if (!p.i) {
            auto* cmd=registry.Find(name);
            Check(cmd && Console::Get().Find(name));
            std::printf(" %s %s",cmd->Name(),cmd->Help());
        }
        orders.rules=&rules;
        receiver=std::make_unique<UserFrameReceiver>(orders,64,64);
        view.session=p.Session()?&driver:nullptr;
        driver.mBeat=p.Beat();
        driver.mEpoch=57;
        driver.mSignal=[this] { ++signals; };
        input.pad.firstBlock=p.Current();
        input.pad.secondActive=p.Pending();
        input.pad.secondBlock=p.Requested();
        input.pad.thirdActive=p.Local();
        input.pad.thirdBlock=p.Held();
        if (p.Held()) local.Hold();
        input.pause.depth=int(p.Depth());
        input.pause.beat=p.Initial();
        input.pause.blocked=p.Blocked();
        input.pause.localDriver=&local;
        if (p.Events()) {
            input.pause.changed.Subscribe(first);
            input.pause.changed.Subscribe(second);
        }
    }
    void Toggle() { registry.Execute(name); }
    void Request(bool value) { if (value) input.RequestPause(); else input.RequestResume(); }
    void Pause() { input.Pause(); }
    void Resume() { input.Resume(); }
    void Frame(U beat,int pausedBy) {
        SimFrame frame;
        frame.mBeat=beat;
        frame.mPausedBy=pausedBy;
        receiver->Apply(frame);
    }
    void Trace() {
        auto& pad=input.pad;
        State(input.pause.depth,pad.firstBlock,pad.secondActive,pad.secondBlock,pad.thirdBlock,
              input.pause.beat,pad.BlocksCancel(),local.LastRelease(),driver.mPendingSince,signals);
    }
};
} // namespace uipause
int main(int argc,char** argv) {
    return uipause::Run<uipause::Native>(argc>1?std::atoi(argv[1]):512);
}
