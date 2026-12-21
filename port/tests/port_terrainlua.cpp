#include "freshscript.h"
#include "terrainlua_fixture.h"
#include "../src/moho/TerrainLua.h"

namespace terrainlua {
using namespace Moho;
static void Play(Sim& sim,const Trial& d) {
    // The fixture owns the mutable STIMap handed to the boot sequence.
    auto& map=const_cast<STIMap&>(*sim.mMap);
    map.SetTerrainType(7,5,0);
    map.SetTerrainType(8,5,221);
    freshscript::Probe(sim.mLua,d.probe);
}
} // namespace terrainlua

int main(int argc,char** argv) {
    return freshscript::Cases<terrainlua::Trial,Moho::TerrainLuaBindings>(argc,argv,terrainlua::Play);
}
