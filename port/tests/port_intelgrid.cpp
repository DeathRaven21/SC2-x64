#include "intelgrid_fixture.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/HeightMap.h"
#include <stdexcept>

namespace intelgrid {
using namespace Moho;
struct Grid {
    HeightMap heights;
    STIMap map;
    CIntelGrid grid;
    Grid(int width,int height,int step) : heights(width,height),map(heights),grid(map,step) {
        Check(&grid.Map()==&map && grid.Step()==step && &map.Heights()==&heights);
        Check(map.Width()==width && map.Height()==height);
    }
    int Width() { return grid.Width(); }
    int Height() { return grid.Height(); }
    int8_t& Cell(int x,int z) { return grid.Cell(x,z); }
    void Coordinates(Vector3 p,int step) { Print(IntelCellAt(p,step)); }
    void Apply(Vector3 p,int r,bool add) { grid.Apply(p,r,add); }
    void Add(Vector3 p,U radius) { grid.Add(p,radius); }
    void Remove(Vector3 p,U radius) { grid.Remove(p,radius); }
    void Delay(Vector3 p,U radius,float delay) { grid.DelayRemoval(p,radius,delay); }
    void Advance(int ticks) { grid.Advance(ticks); }
    void TraceQueue() {
        const auto& queue=grid.Delayed();
        Print(unsigned(queue.size()));
        for (auto& item:queue) Print(item);
    }
};
} // namespace intelgrid

int main(int argc,char** argv) {
    try {
        intelgrid::Grid invalid(1,1,0);
        return 1;
    } catch (const std::invalid_argument&) {}
    return intelgrid::Run<intelgrid::Grid>(argc,argv);
}
