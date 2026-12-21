#include "../src/moho/SimConsoleCommands.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ClientManager.h"
#include "simalias_fixture.h"

namespace ui {
using namespace Moho;
struct Native {
    struct Manager : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage& m) override { simcmd::Packet(m.Data(),m.Size()); }
    } manager;
    CMarshaller sink{manager};
    CSimDriver driver{sink,[]{ return ticks; }};
    UserEntity entities[16];
    ScriptState script;
    Console registry;
    std::unique_ptr<SimConsoleCommands> commands;
    Native() {
        Check(!script.Run(translate,"@test"));
        commands=std::make_unique<SimConsoleCommands>(registry);
        commands->context.lua=script.Get();
        driver.mSignal=[]{ ++signals; };
    }
    ~Native() {
        commands.reset();
        for (auto* name:names) Check(!registry.Find(name));
    }
    void Describe(const char* name) {
        auto* c=registry.Find(name);
        Check(c && Console::Get().Find(name));
        Output(c->Name());Output(c->Help());
    }
    void Run(const Test& t) {
        auto& ui=commands->context;
        ui.session=t.session?&driver:nullptr;
        ui.army=t.input.army;
        std::memcpy(&ui.cursor,t.input.point,12);
        ui.selected.clear();
        U n=0;
        for (auto id:t.input.ids) {
            entities[n].mId={id};
            ui.selected[n].Set(&entities[n]);
            ++n;
        }
        if (t.expired) {
            UserEntity temp;
            ui.selected[n].Set(&temp);
        }
        driver.mBeat=t.beat;
        driver.mEpoch=t.epoch;
        driver.mPendingSince=t.pending;
        registry.Execute(t.command.c_str());
        Number(U(ui.selected.size()));
        Number(U(driver.mPendingSince));Number(U(uint64_t(driver.mPendingSince)>>32));
        if (t.session && t.beat%31==2) {
            SimConsoleRequest request;
            request.text="capture";
            Number(driver.DoSimCommand(request));
        }
    }
};
struct Handler final : IConOutputHandler {
    void Output(const char* s) override { ui::Output(s); }
};
} // namespace ui

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    ui::Handler handler;
    Moho::AddConsoleOutputHandler(handler);
    return ui::Cases<ui::Native>(argc>1?std::atoi(argv[1]):512);
}
