#include "fresh_script.h"
#include "../terrainlua_fixture.h"

namespace terrainlua {
static void Play(U sim,const Trial& d) {
    auto map=Word(sim+0x8d0);
    auto* cells=reinterpret_cast<unsigned char*>(Word(map+0x1428));
    cells[5*Word(map+0x142c)+7]=0;
    cells[5*Word(map+0x142c)+8]=221;
    Run(d.probe);
    d.Describe(cells);
}
} // namespace terrainlua

int main(int argc,char** argv) {
    return freshscript::Cases<terrainlua::Trial>(argc,argv,
        {0x10800b0,0x1080280,0x1080290,0x10802a0,0x10802b0,0x10802c0,0x10802d0,0x10802e0,0x10802f0},terrainlua::Play);
}
