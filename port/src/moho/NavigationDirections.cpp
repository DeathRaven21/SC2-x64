#include "NavigationDirections.h"
#include "PathSearch.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
using Cell=SOCellPos;
using Byte=std::uint8_t;
bool Same(Cell a,Cell b) { return a.x==b.x && a.z==b.z; }
Byte Diagonal(int x,int z,Cell goal) {
    if (x<goal.x) return z<goal.z?6:2;
    return z>=goal.z?14:10;
}
Byte Gradient(const NavigationWave& wave,unsigned i,int x,int z,Cell goal) {
    auto w=wave.mField.grid.width;
    float dx=float(wave.Cost(i-1)-wave.Cost(i+1));
    float dz=float(wave.Cost(i-w)-wave.Cost(i+w));
    float length=dx*dx+dz*dz;
    if (length<=1.e-6f) return Diagonal(x,z,goal);
    std::uint32_t bits;
    std::memcpy(&bits,&length,sizeof(bits));
    bits=(bits>>1)+0x1fc00000u;
    std::memcpy(&length,&bits,sizeof(bits));
    float inverse=1.f/length;
    return PathDirectionIndex({dx*inverse,dz*inverse});
}
} // namespace

Cell StepDirection(const PathGrid& grid,Cell p) {                             // 0xb56730
    static constexpr Cell steps[]{{0,-1},{0,-1},{1,-1},{1,0},{1,0},{1,0},{1,1},{0,1},
                                   {0,1},{0,1},{-1,1},{-1,0},{-1,0},{-1,0},{-1,-1},{0,-1}};
    auto step=steps[grid.LinearAt(p)&15];
    return {std::int16_t(p.x+step.x),std::int16_t(p.z+step.z)};
}

const char* NavigationDirections::Name(Byte d) {
    constexpr const char* names[]{" N","N1","NE","0E"," E","E1","SE","S0",
                                  " S","1S","SW","W1"," W","0W","NW","0N","00"};
    return names[d<16?d:16];
}

unsigned NavigationWave::Lowest(unsigned i) const {
    auto w=unsigned(mField.grid.width);
    if (i>=mBytes.size()/3) return i;
    unsigned best=i;
    for (auto j:{i-1,i+1,i-w,i-w-1,i-w+1,i+w,i+w-1,i+w+1})
        if (j<mBytes.size()/3 && Cost(j)<=Cost(best)) best=j;
    return best;
}

void NavigationDirections::Resize(Cell goal,unsigned w,unsigned h,Cell origin) {
    if (w>65535 || h>65535) throw std::length_error("direction grid dimensions");
    if (grid.width!=w || grid.height!=h) bytes.assign(std::size_t(w)*h,0);
    grid={std::uint16_t(w),std::uint16_t(h),origin,bytes.data()};
    target=goal;
    flags&=~2u;
}

void NavigationDirections::Resize(Cell goal,Cell low,Cell high) {
    Resize(goal,high.x-low.x+1,high.z-low.z+1,low);
}

void NavigationDirections::Build(const NavigationWave& wave,Cell goal) {
    const auto& costs=wave.mField.grid;
    if (Same(goal,{-1,-1})) goal={std::int16_t((costs.origin.x+costs.width)>>1),
                                std::int16_t((costs.origin.z+costs.height)>>1)};
    int w=grid.width,h=grid.height;
    if (!w || !h) return;
    // The outer ring always points back into the buffer.
    std::fill_n(bytes.begin(),w,0x18);
    std::fill_n(bytes.end()-w,w,0x10);
    for (int z=1;z<h-1;++z) {
        bytes[z*w]=0x14;
        bytes[z*w+w-1]=0x1c;
    }
    bytes[0]=0x16;
    bytes[w-1]=0x1a;
    bytes[bytes.size()-w]=0x12;
    bytes.back()=0x1e;

    auto x0=std::max(grid.origin.x,costs.origin.x)+1;
    auto z0=std::max(grid.origin.z,costs.origin.z)+1;
    auto x1=std::min(grid.origin.x+w,costs.origin.x+costs.width)-1;
    auto z1=std::min(grid.origin.z+h,costs.origin.z+costs.height)-1;
    for (int z=z0;z<z1;++z) {
        unsigned i=(z-costs.origin.z)*costs.width+x0-costs.origin.x;
        unsigned j=(z-grid.origin.z)*w+x0-grid.origin.x;
        for (int x=x0;x<x1;++x,++i,++j) {
            auto& b=bytes[j];
            if (!(wave.mBytes[i*3+2]&8)) b=Byte((b&0x60)|0x90|Diagonal(x,z,goal));
            else if (wave.Cost(i)==0xffff) b&=0x60;
            else b=Byte((b&0x40)|0x10|Gradient(wave,i,x,z,goal));
        }
    }
    flags|=2;
}

bool NavigationDirections::Trace(std::vector<Cell>& path,Cell start,unsigned limit) const {
    path.clear();
    if (Same(start,{-1,-1}) || bytes.empty()) return false;
    auto cell=ClampToPathGrid(grid,start);
    for (unsigned n=1;n<limit && !Same(cell,target);++n) {
        path.push_back(cell);
        auto next=StepDirection(grid,cell);
        float x=float(cell.x-target.x),z=float(cell.z-target.z);
        if (x*x+z*z<=2.f) break;
        cell=next;
    }
    return path.size()>1;
}
} // namespace Moho
