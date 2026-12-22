#include "../src/moho/ClientManager.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimDriver.h"
#include "../src/moho/SimDriverInput.h"
#include "../src/moho/SimulationControl.h"
#include "driverinput_fixture.h"
#include <windows.h>

namespace driverinput {
using namespace Moho;
struct Native {
    CClientManagerImpl local{1,1,false};
    CMarshaller send{local};
    static inline std::int64_t now=0;
    CSimDriver driver{send,[]{ return now; }};
    InputSnapshot snapshot;
    Sim sim;
    Native() { driver.mSignal=[] { ++signals; }; }
    void Begin(const Sample& s) {
        signals=0;
        now=s.now;
        driver.mBeat=s.trial;
        driver.mEpoch=s.epoch;
        driver.mPendingSince=s.trial%7 ? 0:0x76543210;
        driver.SetInputFlag(s.flag);
        driver.SetFocusArmy(s.focus);
        BVIntSet ids;
        for (U i=0;i<s.trial%5;++i) ids.Add(2+191*i);
        driver.SetSelection(ids);
    }
    void Update(const Sample& s,U step) {
        if (step>0 && step!=2) driver.mPendingSince=0;
        std::vector<draw::Camera> cameras(s.count);
        for (U i=0;i<s.count;++i) Configure(cameras[i],i,s,step);
        driver.SetCameras(cameras);
        std::printf(" %u/",signals);
        floats::Print(driver.mPendingSince);
    }
    void Capture() {
        {
            std::lock_guard guard(driver.mCommandLock);
            snapshot.Capture(driver);
        }
        snapshot.Apply(sim);
        auto& control=SIM_Control(sim);
        auto& cameras=control.mCameras;
        Check(sim.DebugCamera()==(cameras.empty()?nullptr:&cameras.front()));
        Check(control.mSelection.Equals(driver.mSelection));
        std::printf("%d/%u/%u/%u/%u ",int(sim.mFocusArmy),unsigned(control.mInputFlag),
                    U(cameras.size()),U(cameras.capacity()),U(control.mSelection.Count()));
        for (auto& camera:cameras) Show(camera);
        if (!cameras.empty()) for (int i=0;i<2;++i) {
            draw::Camera copy(cameras.front());
            Check(copy.local.planes.mStart!=cameras.front().local.planes.mStart);
            Check(copy.world.planes.mStart!=cameras.front().world.planes.mStart);
            Show(copy);
        }
    }
};
} // namespace driverinput
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return driverinput::Cases<driverinput::Native>(argc,argv);
}
