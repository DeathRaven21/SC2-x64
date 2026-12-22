#include "NavigationConsole.h"
#include "NavigationPaths.h"
#include "NavigationPathLayer.h"
#include "NavigationWave.h"
#include "NavigationDirections.h"
#include "Sim.h"
#include "SimConsole.h"
#include "gpg/FileStream.h"
#include <algorithm>

namespace Moho {
namespace {
template<class T> bool Take(gpg::Stream& stream,T& value) {
    return stream.ReadBlock(reinterpret_cast<char*>(&value),sizeof value)==sizeof value;
}
template<class T> void Write(gpg::Stream& stream,T value) {
    stream.WriteBlock(reinterpret_cast<const char*>(&value),sizeof value);
}

// The dimensions are from disk. Consume long arrays incrementally so
// a short diagnostic file can't request a full 65535 by 65535 grid.
template<class T> bool ReadArray(gpg::Stream& stream,std::vector<T>& bytes,unsigned size) {
    if (size>0xffffffffu/sizeof(T)) return false;
    std::vector<T> temp;
    for (unsigned used=0;used<size;) {
        unsigned n=std::min(65536u/unsigned(sizeof(T)),size-used);
        temp.resize(used+n);
        if (stream.ReadBlock(reinterpret_cast<char*>(temp.data()+used),n*sizeof(T))!=n*sizeof(T)) return false;
        used+=n;
    }
    bytes.swap(temp);
    return true;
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
    Write(stream,wave.NeighborCount());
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

bool NavigationPathLayer::Load(const char* name) {
    gpg::FileStream file(name,gpg::Stream::ModeReceive,3);
    return Read(file);
}

bool NavigationPathLayer::Read(gpg::Stream& stream) {
    char tag[5];
    if (!Take(stream,tag)) return false;
    if (tag[0]!='B') return true;
    std::uint16_t width,height;
    unsigned storedCount;
    SOCellPos origin;
    // The diagnostic reader expects an origin after the byte count.
    // The separate 0xb55540 debug writer omits it.
    if (!Take(stream,width) || !Take(stream,height) ||
        !Take(stream,storedCount) || !Take(stream,origin)) return false;
    unsigned size=unsigned(width)*height;
    if (!ReadArray(stream,bytes,size)) return false;
    grid={width,height,origin,bytes.data()};
    return true;
}

bool NavigationDirections::Save(const char* name) const {
    gpg::FileStream file(name,gpg::Stream::ModeSend,0);
    return WriteGrid(file);
}

bool NavigationDirections::Load(const char* name) {
    gpg::FileStream file(name,gpg::Stream::ModeReceive,3);
    return ReadGrid(file);
}

bool NavigationDirections::WriteGrid(gpg::Stream& stream) const {
    stream.WriteBlock("BIN0",5);
    Write(stream,grid.width);
    Write(stream,grid.height);
    if (!bytes.empty()) {
        auto n=unsigned(grid.width)*grid.height;
        if (n>bytes.size()) return false;
        stream.WriteBlock(reinterpret_cast<const char*>(bytes.data()),n);
    }
    return true;
}

bool NavigationDirections::ReadGrid(gpg::Stream& stream) {
    char tag[5];
    std::uint16_t width,height;
    if (!Take(stream,tag) || !Take(stream,width) || !Take(stream,height) ||
        !ReadArray(stream,bytes,unsigned(width)*height)) return false;
    grid={width,height,grid.origin,bytes.data()};
    return true;
}

bool NavigationWave::SaveField(const char* name) const {
    gpg::FileStream file(name,gpg::Stream::ModeSend,0);
    return WriteField(file);
}

bool NavigationWave::LoadField(const char* name) {
    gpg::FileStream file(name,gpg::Stream::ModeReceive,3);
    return ReadField(file);
}

bool NavigationWave::WriteField(gpg::Stream& stream) const {
    const auto& g=mField.grid;
    stream.WriteBlock("BIN0",5);
    Write(stream,g.width);
    Write(stream,g.height);
    if (!mBytes.empty()) {
        auto n=std::size_t(g.width)*g.height*3;
        if (n>mBytes.size() || n>0xffffffffu) return false;
        stream.WriteBlock(reinterpret_cast<const char*>(mBytes.data()),unsigned(n));
    }
    Write(stream,mFrontCount);
    Write(stream,unsigned(mFront.size()));
    // The independent field reader expects an index list after these
    // counts. The diagnostic writer ends immediately after the second.
    return true;
}

bool NavigationWave::ReadField(gpg::Stream& stream) {
    char tag[5];
    std::uint16_t width,height;
    if (!Take(stream,tag) || !Take(stream,width) || !Take(stream,height)) return false;
    unsigned count=unsigned(width)*height;
    unsigned active,total;
    std::vector<Byte> cells;
    std::vector<unsigned> indices;
    if (count>0xffffffffu/3 || !ReadArray(stream,cells,count*3) ||
        !Take(stream,active) || !Take(stream,total) || !ReadArray(stream,indices,total)) return false;
    auto& g=mField.grid;
    if (width!=g.width || height!=g.height) g.data=nullptr;
    g.width=width;g.height=height;
    mBytes.swap(cells);
    mField.packedCosts=mBytes.data();
    mFrontCount=active;
    mFront.swap(indices);
    return true;
}

bool NavigationWave::Read(gpg::Stream& stream) {
    if (!mNeighbors.empty()) std::vector<unsigned>().swap(mNeighbors);
    std::uint8_t flag2,flag4;
    if (!Take(stream,mThreshold) || !Take(stream,mSavedCount) || !Take(stream,mIteration) ||
        !Take(stream,flag2) || !Take(stream,flag4)) return false;
    mField.flags=std::uint8_t((mField.flags&~0x14u)|((flag2&1)<<2)|((flag4&1)<<4));
    return Take(stream,mStopAt) && Take(stream,mProgress);
}

bool NavigationPaths::Load(const char* name,const PathGrid* fallback) {
    Clear();
    gpg::FileStream file(name,gpg::Stream::ModeReceive,3);
    // The diagnostic reader consumes the five-byte tag without validating it.
    char tag[5];
    unsigned count;
    if (!Take(file,tag) || !Take(file,count)) return false;
    for (unsigned i=0;i<count;++i) {
        unsigned id;
        int x,z;
        float radius;
        if (!Take(file,id) || !Take(file,x) || !Take(file,z) || !Take(file,radius)) return false;
        auto route=Create(EPathMoveType(0),{float(std::int16_t(x)),float(std::int16_t(z))},radius,id);
        auto& state=route->State();
        state.mCosts=state.mActiveCosts=fallback;
        std::uint8_t bit1,bit4,bit6,priority;
        if (!Take(file,bit1) || !Take(file,bit4) || !Take(file,bit6) ||
            !Take(file,priority) || !Take(file,state.mSolverId)) return false;
        state.mFlags18=std::uint8_t((state.mFlags18&~0x52u)|((bit1&1)<<1)|((bit4&1)<<4)|((bit6&1)<<6));
        state.mFlags19=std::uint8_t((state.mFlags19&~1u)|(priority&1));
    }
    if (!Take(file,count) || (count && !fallback)) return false;
    for (unsigned i=0;i<count;++i) {
        auto wave=std::make_unique<NavigationWave>();
        wave->Reset();
        wave->Resize(*fallback);
        unsigned id;
        if (!Take(file,id) || !wave->Read(file)) return false;
        // The stream ID selects a table slot. The wave's own ID remains zero.
        mWaves.push_back(std::move(wave));
        if (!InsertSolver(id,mWaves.back().get())) mWaves.pop_back();
    }
    return true;
}

void NAV_RegisterCommands() {
    static CSimConFunc save("gpnav_Save",false,SaveNavigation);                 // 0x107eb50
}
} // namespace Moho
