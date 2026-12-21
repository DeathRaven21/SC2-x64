#include "purge_fixture.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"

namespace purge {
using namespace Moho;
struct Native {
    ScriptState vm;
    Sim sim;
    EntityDB db;
    std::unique_ptr<Entity> objects[count];
    CSimConCommand* command;
    Native() {
        SIM_RegisterVariables();
        command=CSimConCommand::Find("Purge");
        Check(command && !command->mUnrestricted && !command->AsVariable());
        sim.mLua=vm.Get();
        for (U i=0;i<count;++i) {
            U prefix=Prefix(i);
            if ((prefix>>28)==3) objects[i]=std::make_unique<ReconBlip>();
            else objects[i]=std::make_unique<Entity>();
            auto& e=*objects[i];
            e.mSim=&sim;
            e.mConstant.mEntity=db.Allocate(prefix);
            db.Bind(e.mConstant.mEntity,e);
        }
    }
    ~Native() {
        for (auto& e:objects) db.Release(e->mConstant.mEntity);
    }
    void Prepare(bool enabled,bool active) {
        sim.mConsole.mCheatsEnabled=enabled;
        sim.mEntities=active ? &db : nullptr;
    }
    void Direct() { command->Execute(sim,{"Purge","prop","1"},{}); }
    void Execute(const char* line) { SIM_ExecuteCommand(sim,line); }
    void Show() {
        for (const auto& text:sim.mConsole.mMessages) std::printf("[%s]",text.c_str());
        sim.mConsole.mMessages.clear();
        for (auto* e:sim.mDestroyed) floats::Print(e->mConstant.mEntity.value);
        sim.mDestroyed.clear();
        std::putchar('/');
        auto* head=&sim.mDirty;
        while (!head->Empty()) {
            auto* p=static_cast<Entity::DirtyLink*>(head->mNext);
            Check(p->entity->mUnknown1A1);
            floats::Print(p->entity->mConstant.mEntity.value);
            p->entity->mUnknown1A1=false;
            p->Unlink();
        }
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
    }
};
} // namespace purge

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return purge::Run<purge::Native>(argc,argv);
}
