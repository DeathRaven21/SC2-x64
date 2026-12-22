#include "../src/moho/SimLog.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimulationControl.h"
#include "beatlogs_fixture.h"

namespace beatlogs {
using namespace Moho;
struct Native {
    Sim sim;
    SimControlState& state=SIM_Control(sim);
    explicit Native(Trial trial) {
        sim.mBeat=trial.Start();
        SIM_OpenLog(sim,{trial.Directory(),trial.Keep(),Open,Close,Remove});
    }
    void Rotate(U beat,int limit,bool desync) {
        sim.mBeat=beat;
        auto* setting=dynamic_cast<TSimConVar<int>*>(CSimConCommand::Find("sim_SyncLogCount"));
        Check(setting);
        setting->Get(sim)=limit;
        if (desync) {
            state.traceEnabled=false;
            state.trace.clear();
        }
        SIM_RotateLog(sim);
        std::printf(" %u%u/%u",unsigned(sim.mLogFile!=nullptr),unsigned(state.traceEnabled),U(state.trace.size()));
        for (auto& name:state.trace) std::printf(" [%s]",name.c_str());
    }
    ~Native() {
        SIM_CloseLog(sim);
        Check(!sim.mLogFile && state.trace.empty());
        // Externally owned streams must survive both rotation and shutdown.
        sim.mLogFile=Marker();
        SIM_RotateLog(sim);
        SIM_CloseLog(sim);
        Check(sim.mLogFile==Marker());
        sim.mLogFile=nullptr;
    }
};
} // namespace beatlogs
int main(int argc,char** argv) {
    Moho::SIM_RegisterVariables();
    return beatlogs::Cases<beatlogs::Native>(argc,argv);
}
