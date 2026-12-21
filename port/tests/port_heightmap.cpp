#include "../src/moho/HeightMap.h"
#include "heightmap_fixture.h"

using Moho::HeightMap;
static void Lifecycle() {
    HeightMap m(8,8);
    m.Fill({0,0,9,9},4.5f);
    const auto& source=m.GetLevel(1);
    std::vector<HeightMap::Level> levels;
    levels.resize(7);
    levels.resize(2);
    levels.insert(levels.begin()+1,3,source);
    levels.insert(levels.begin(),1,source);
    levels.erase(levels.begin()+1,levels.begin()+3);
    levels.insert(levels.begin(),6,source);
    for (auto& l:levels) {
        heightmap::Print(l.width);
        if (l.width) {
            if (l.ranges.data()==source.ranges.data()) std::abort();
            heightmap::Print(l.ranges[0]);
        }
    }
    std::putchar('\n');
}

static void Edges() {
    HeightMap m(4,4);
    uint16_t source[12];
    for (int i=0;i<12;++i) source[i]=uint16_t(i+1);
    m.Copy({0,3,3,5},source,4);
    heightmap::Dump(m);
    std::putchar('\n');
    m.Copy({0,4,3,5},source,4);
    if (m.Data()[20]!=1) std::abort();
    heightmap::Dump(m);
    std::putchar('\n');
    HeightMap tall(2,8);
    tall.Fill({1,1,7,2},2);
    if (tall.Data()[5]!=256 || tall.Data()[6]) std::abort();
    HeightMap odd(7,5);
    odd.Fill({0,0,7,6},2);
    if (odd.GetLevel(1).width!=3 || odd.GetLevel(1).height!=2 ||
        odd.GetLevel(1).ranges.size()!=6 || odd.Range(0,0,1).high!=256) std::abort();
    HeightMap tiny(1,1);
    tiny.Fill({0,0,2,2},4);
    if (tiny.LevelCount()!=0 || tiny.Range(0,0).high!=512) std::abort();
}

int main(int argc,char** argv) {
    Lifecycle();
    Edges();
    return heightmap::Run<HeightMap>(argc,argv);
}
