#pragma once
#include "freshproduction_fixture.h"

namespace propcreate {
using namespace freshproduction;
struct Item {
    const char* name;
    float pose[7];
    float scale;
    bool flag;
};
struct Scene : Request {
    static constexpr unsigned slots=4;
    enum Source { Explicit,MapFile,Empty,SkipMap,SkipExplicit };
    Source source;
    unsigned Expected() const { return source==Explicit || source==MapFile ? 3u:0u; }
    Item props[slots]{};
    std::string records;
    explicit Scene(U i) : Request(i),source(Source(i/8%5)) {
        count=1;
        focusArmy=0;
        mask=1;
        teamOptions=R"(
setup0.Civilian=nil setup0.AIPersonality=nil setup0.Human=true
options.UnitCap=100 options.PrebuiltUnits='Off' options.NoRushOption='Off'
)";
        callbacks=std::string(setupUnits)+R"(
function unit:OnLayerChange(new,old) result=result..'L'..new..old end
function unit:OnCreate() result=result..'C' end
)";
        if (i&1) {
            map.hasWater=1;
            map.elevation=9.f;
            map.BuildPayload(31,0,true);
        }
        for (U k=0;k<slots;++k) {
            auto& p=props[k];
            p.name=k==0?"ROCK":k==1?"missing":k==2?"terrain\\TREES\\tall":"terrain/trees/tall";
            p.pose[k%2 ? 2:0]=1;
            p.pose[4]=float(64+k*32+i%12);
            p.pose[5]=float(i%7)*.125f;
            p.pose[6]=float(96+k*16+i%15);
            p.scale=(k+1)*.25f+(i%5)*.0625f;
            p.flag=bool((i+k)&1);
        }
        char code[1500];
        int n=std::snprintf(code,sizeof code,R"(
RegisterPropBlueprint{
 BlueprintId='rock',Source='/rocks/rock_prop.bp',ScriptModule='/class.lua',
 Categories={'LAND'},SizeX=2,SizeY=3,SizeZ=2,
 Defense={Health=%u,MaxHealth=100},Display={UniformScale=1.25},
 Economy={MassValue=55,EnergyValue=9.5,ReclaimTime=23.75},
 Footprint={SizeX=2,SizeZ=2,OccupancyCaps=1},
 Physics={BlockPath=%s,Destructable=%s},
}
RegisterPropBlueprint{
 BlueprintId='terrain/trees/tall',Source='/terrain/trees/tall_prop.bp',ScriptModule='/class.lua',
 Categories={'TREE'},SizeX=2,SizeY=4,SizeZ=2,Display={UniformScale=2.5},
 Defense={Health=2,MaxHealth=2},Economy={EnergyValue=%u},
 Footprint={SizeX=3,SizeZ=4,OccupancyCaps=1},
 Physics={BlockPath=%s,Destructable=%s},
}
)",12+i%87,(i&2)?"true":"false",(i&4)?"true":"false",i%63,
            (i&2)?"false":"true",(i&4)?"false":"true");
        Verify(n>0 && std::size_t(n)<sizeof code);
        records.assign(code,std::size_t(n));
    }
};
inline void Mask(const U* bits,U stride,const Item& p) {
    U mask=0;
    for (int z=int(p.pose[6])-2;z<int(p.pose[6])+3;++z) {
        for (int x=int(p.pose[4])-2;x<int(p.pose[4])+3;++x)
            mask=(mask<<1)|((bits[stride*z+(x>>5)]>>(x&31))&1);
    }
    armycreate::Show(mask);
}
} // namespace propcreate
