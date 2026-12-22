#include "freshscript.h"
#include "terrainlua_fixture.h"
#include "../src/moho/TerrainLua.h"
#include "../src/moho/SimFrame.h"

namespace terrainlua {
using namespace Moho;
static void Play(Sim& sim,const Trial& d) {
    // The fixture owns the mutable STIMap handed to the boot sequence.
    auto& map=const_cast<STIMap&>(*sim.mMap);
    map.SetTerrainType(7,5,0);
    map.SetTerrainType(8,5,221);
    const auto& original=map.Heights();
    const auto sample=original.Data()[3*original.Width()+2];
    bool borrowed=!map.SharedHeights();
    freshscript::Probe(sim.mLua,d.probe);
    if (borrowed) Verify(original.Data()[3*original.Width()+2]==sample);
    auto current=map.SharedHeights();
    Verify(current && current.get()==&sim.mMap->Heights());
    Verify(current->Data()[3*current->Width()+2]==1000);
}
} // namespace terrainlua

int main(int argc,char** argv) {
    return freshscript::Cases<terrainlua::Trial,Moho::TerrainLuaBindings>(argc,argv,terrainlua::Play);
}
