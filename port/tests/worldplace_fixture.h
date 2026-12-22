#pragma once
#include "worldbuild_fixture.h"
#include "float_fixture.h"
#include <string>

namespace worldselect {
inline std::string PlaceCatalog() {
    std::string data=dispatchRecords;
    data.insert(data.find("'RALLYPOINT'"),"'DRAGBUILD',");
    return data;
}

struct PlacePlan : BuildPlan {
    U index,kind,keys;
    U sizeX,sizeZ;
    float final[3];
    bool pad,append,subset;
    U entries,type,displayWidth;
    struct Deposit { int x,z; U type; };
    static constexpr Deposit deposits[]{{21,17,1},{18,22,2},{15,21,1},{27,15,2},
                                         {19,13,1},{16,18,2},{26,17,1},{32,22,2}};
    float width=4,height=3;
    struct Entry {
        float offset[3];
        U index;
        const char* name;
    };
    Entry GetEntry(unsigned n) const {
        return {{float(4*n)-2.5f,0,n?1.25f:-1.f},n,"factory"};
    }
    explicit PlacePlan(U i) : BuildPlan(i),index(i),kind(i%17?i%2+2:0),
        keys((i/2)%4==0?0:(i/2)%4==1?1:(i/2)%4==2?512:32),
        sizeX(1+i%3),sizeZ(1+(i/3)%3),pad(i%7==2),append(i%13==4),subset(i%9==6) {
        entries=(i%5==3 || i%5==4)?1+(i/7)%3:0;
        type=(i/3)%4;
        if (type==1) type=0;
        displayWidth=20u<<((i/11)%4);
        if (type) {
            sizeX=sizeZ=2;
            deposit=true;
        }
        for (int c=0;c<3;++c) p.cursor[c]=final[c]=point[c];
        if (i%10) {
            final[0]+=float(int((i*17)%19)-9);
            final[2]+=float(int((i*47)%17)-8);
        }
    }
    float SearchRadius() const {
        constexpr float radii[]{4.f,4.f,1.f,2.5f,5.5f,0.f,-1.f};
        return radii[index%7];
    }
    float SnapFactor() const {
        constexpr float factors[]{.2f,.2f,0.f,.75f,-.125f};
        return factors[(index/7)%5];
    }
    std::int16_t CellX() const {
        return index%19==3 ? -1 : index%19==4 ? 255 : std::int16_t(int(index%7)+18);
    }
    std::int16_t CellZ() const {
        return index%17==2 ? -2 : index%17==6 ? 254 : std::int16_t(int((index/5)%7)+15);
    }
    std::string Script() const {
        std::string mode=kind==2?"build":kind==3?"buildanchored":"ping";
        return "result='' function import(p) assert(p=='/lua/ui/game/commandmode.lua') "
               "return {GetCommandMode=function() result=result..'G' return '"+mode+
               "',{name='factory'} end} end";
    }
};
template<class Driver,class Rules> void PlaceCases(Rules rules,U count) {
    Data grids;
    std::vector<unsigned char> water(area,1);
    std::vector<std::uint16_t> heights((side+1)*(side+1),256);
    heights[18*(side+1)+22]=258;
    for (U i=0;i<count;++i) {
        PlacePlan plan(i);
        grids.costs[18*side+22]=plan.blockLand?255:1;
        water[18*side+22]=plan.blockWater?255:1;
        Driver driver(grids,rules);
        driver.Apply(plan.p);
        Show(i);
        driver.Place(plan,heights.data(),water.data());
        std::putchar('\n');
    }
}
} // namespace worldselect
