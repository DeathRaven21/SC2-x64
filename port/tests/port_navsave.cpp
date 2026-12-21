#include "navschedule_native.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "navsave_fixture.h"

namespace navsave {
using namespace Moho;
struct Native : Manager {
    using Manager::Manager;
    bool Active(U id) { return paths.HasSolver(id); }
    void Save(const Arguments& args) {
        Sim sim;
        auto* command=CSimConCommand::Find("gpnav_Save");
        Require(command && !command->mUnrestricted);
        command->Execute(sim,{},{}); // No path service attached yet.
        Require(fs::is_empty(fs::current_path()));
        sim.mPathGrids=&paths.Grids();
        command->Execute(sim,args,{});
    }
};
} // namespace navsave

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    Moho::SIM_RegisterVariables();
    return navsave::Run<navsave::Native>(argc,argv);
}
