#include "../src/moho/SimChecksum.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimulationControl.h"
#include "framesync_fixture.h"

namespace framesync {
using namespace Moho;
struct Native {
    Sim sim;
    explicit Native(U period) {
        if (SIM_ChecksumPeriod(sim)!=50) std::abort();
        auto* setting=dynamic_cast<TSimConVar<int>*>(CSimConCommand::Find("sim_ChecksumPeriod"));
        setting->Get(sim)=int(period);
        sim.mSync.Init();
    }
    void Set(U slot,const Checksum& value) { SIM_Control(sim).history[slot]=value; }
    Checksum Read(U slot) { return SIM_Control(sim).history[slot]; }
    Checksum Pending() {
        Checksum result;
        sim.mSync.Final(result.data());
        return result;
    }
    void Publish(U beat,const void* data,U size) {
        sim.mBeat=beat;
        sim.mSync.Update(data,size);
        SIM_PublishChecksum(sim);
    }
};
}
int main(int argc,char** argv) { return framesync::Run<framesync::Native>(argc,argv); }
