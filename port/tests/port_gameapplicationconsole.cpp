#include "GameApplicationConsole.h"
#include "GameApplicationTrace.h"
#include "GameRules.h"
#include "ThreadDispatch.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include "gameapplicationconsole_fixture.h"

namespace applicationconsole {
using namespace Moho;
struct Native final : IConOutputHandler {
    struct Rules final : RRuleGameRules {
        int ordinal=0;
        BlueprintIndex<RUnitBlueprint> values,empty;
        int NextBlueprintOrdinal() override { return ordinal++; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
        const BlueprintIndex<RUnitBlueprint>* Units() const override {
            return applicationconsole::Units()?&values:&empty;
        }
    } rules;
    Console console;
    std::unique_ptr<GameApplicationConsole> commands;
    std::unique_ptr<GameApplicationTrace> trace;
    SimConsoleContext view;
    RUnitBlueprint bps[3]{{ids[0],&rules},{ids[1],&rules},{ids[2],&rules}};
    UserUnit units[3];
    void Output(const char* text) override { Print(text); }
    Native() {
        MainThreadDispatcher().RegisterCurrentThread();
        AddConsoleOutputHandler(*this);
        UNIT_RegisterBlueprintReflection();
        for (U i=0;i<3;++i) {
            bps[i].mBlueprintId=ids[i];
            bps[i].mDisplay.mDisplayName=titles[i];
            bps[i].mDescription="Mark description";
            auto ref=gpg::REF_MakeDynamic(&bps[i]);
            Check(ref.mObj==&bps[i] && ref.mType==gpg::RTYPE_Of<RUnitBlueprint>());
            units[i].mBlueprint=&bps[i];
            rules.values.emplace(ids[i],&bps[i]);
        }
        GameApplicationTrace::Services host;
        host.open=Open;
        host.write=Write;
        host.frequency=Rate;
        host.close=Close;
        trace=std::make_unique<GameApplicationTrace>(std::move(host));
        commands=std::make_unique<GameApplicationConsole>(console);
        commands->rules=&rules;
        commands->trace=trace.get();
        commands->userState=UserState;
        commands->showLuaWindow=ShowWindowEvent;
        commands->edit=[this](const gpg::RRef& r,const char* caption) {
            Check(r.mType==gpg::RTYPE_Of<RUnitBlueprint>());
            for (U i=0;i<3;++i) if (r.mObj==&bps[i]) { Edit(i,caption);return; }
            Check(false);
        };
    }
    void DescribeCommand(const char* name) {
        auto* c=console.Find(name);
        Check(c);
        Describe(c->Name(),c->Help());
    }
    void Begin() {
        view.selected.clear();
        commands->view=Session()?&view:nullptr;
        for (U i=0;i<Selection();++i) view.selected.try_emplace(i+1,&units[2-i]);
    }
    void Dispatch(const char* name,const ConsoleArgs& values) {
        ConsoleArgs args{name};
        args.insert(args.end(),values.begin(),values.end());
        console.Find(name)->Execute(args);
    }
    ~Native() {
        commands.reset();
        for (const auto& c:names) Check(!console.Find(c.name));
        RemoveConsoleOutputHandler(*this);
    }
};
} // namespace applicationconsole
int main(int argc,char** argv) { return applicationconsole::Run<applicationconsole::Native>(argc,argv); }
