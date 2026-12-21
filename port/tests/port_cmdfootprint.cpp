#include "command_map.h"
#include "cmdfootprint_fixture.h"
#include "../src/moho/CommandFootprint.h"

namespace cmdfootprint {
struct Native : destination::Native {
    bool Intersect(Rect2i r,Pos p,bool strict) { return Moho::CellIntersects(r,{p.x,p.z},strict); }
    bool Trace(Pos a,Pos b) { return FootprintPathClear(world.view,units[0],{a.x,a.z},{b.x,b.z}); }
    bool PathTo(Vector3 p) { return UnitPathClear(units[0],p); }
    bool CenterAt(Center c) { return CommandCenterClear(world.view,units[0],{c.x,c.z}); }
    bool Standing(bool attached) {
        units[0].mUnknown9AF=attached;
        return UnitPositionClear(units[0]);
    }
};
} // namespace cmdfootprint

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return cmdfootprint::Run<cmdfootprint::Native>(argc>1?std::atoi(argv[1]):4096);
}
