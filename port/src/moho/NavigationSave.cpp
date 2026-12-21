#include "NavigationConsole.h"
#include "NavigationPaths.h"
#include "NavigationWave.h"
#include "Sim.h"
#include "SimConsole.h"
#include "gpg/FileStream.h"

namespace Moho {
namespace {
template<class T> void Write(gpg::Stream& stream,T value) {
    stream.WriteBlock(reinterpret_cast<const char*>(&value),sizeof value);
}

bool WriteCosts(gpg::Stream& stream,const PathGrid& grid) {                    // 0xb55540
    stream.WriteBlock("BIN0",5);
    Write(stream,grid.width);
    Write(stream,grid.height);
    auto count=unsigned(grid.width)*grid.height;
    Write(stream,count);
    if (grid.data) stream.WriteBlock(reinterpret_cast<const char*>(grid.data),count);
    return true;
}

bool SaveCosts(const PathGrid& grid,const char* name) {                         // 0xb55420
    gpg::FileStream file(name,gpg::Stream::ModeSend,0);
    return WriteCosts(file,grid);
}

bool WriteSolver(gpg::Stream& stream,const NavigationWave& wave) {             // 0xb49c90
    Write(stream,wave.mThreshold);
    Write(stream,unsigned(wave.mNeighbors.size()));
    Write(stream,wave.mIteration);
    stream.PutByte((wave.mField.flags>>2)&1);
    stream.PutByte((wave.mField.flags>>4)&1);
    Write(stream,wave.mStopAt);
    Write(stream,wave.mProgress);
    return true;
}

void SaveNavigation(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {         // 0x83eb10
    auto* grids=sim.mPathGrids;
    if (!grids || !grids->service || grids->costs.empty() || !grids->costs[0]) return;
    std::string base=args.size()==2 ? args[1].c_str():"test";
    SaveCosts(*grids->costs[0],(base+".cost").c_str());
    grids->service->Save((base+".paths").c_str());
    // The executable builds the .agents name and discards it without a write.
}
} // namespace

bool NavigationPaths::Save(const char* name) const {
    gpg::FileStream file(name,gpg::Stream::ModeSend,0);
    file.WriteBlock("BIN0",5);
    Write(file,unsigned(mOrder.size()));
    for (auto id:mOrder) {
        const auto& route=*mRoutes[id];
        const auto& s=route.State();
        Write(file,route.Id());
        Write(file,int(s.mGoalCell.x));
        Write(file,int(s.mGoalCell.z));
        Write(file,float(s.mReuseRadius));
        file.PutByte((s.mFlags18>>1)&1);
        file.PutByte(s.mDirections!=nullptr);
        file.PutByte((s.mFlags18>>6)&1);
        file.PutByte(s.mFlags19&1);
        Write(file,s.mSolverId);
    }
    Write(file,ActiveCount());
    for (unsigned id=mSlots[0].next;id;id=mSlots[id].next) {
        const auto& wave=*mSlots[id].wave;
        Write(file,wave.mId);
        WriteSolver(file,wave);
    }
    return true;
}

void NAV_RegisterCommands() {
    static CSimConFunc save("gpnav_Save",false,SaveNavigation);                 // 0x107eb50
}
} // namespace Moho
