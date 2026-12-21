#pragma once
#include "userorders_fixture.h"
#include <array>

namespace userretarget {
using userorders::Show;
using userorders::Wire;
using userorders::U;
inline void Verify(bool condition,unsigned line=__builtin_LINE()) {
    if (!condition) { std::fprintf(stderr,"userretarget at %u\n",line);std::abort(); }
}
constexpr const char* records=R"lua(
RegisterUnitBlueprint{BlueprintId='landunit',Categories={'MOBILE'}}
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'TRANSPORTATION'}}
RegisterUnitBlueprint{BlueprintId='platform',Categories={'AIRSTAGINGPLATFORM'}}
RegisterUnitBlueprint{BlueprintId='ferrymarker',Categories={'FERRYBEACON'}}
RegisterUnitBlueprint{BlueprintId='builder',Categories={'COMMAND'}}
RegisterUnitBlueprint{BlueprintId='engineer',Categories={'COMMANDER'}}
)lua";
constexpr unsigned side=256,area=side*side;
constexpr unsigned cell=18*side+22;
struct Data {
    std::array<unsigned char,area> regions{},costs{};
    Data() { regions.fill(1);costs.fill(1); }
    void Apply(U i) {
        regions[cell]=i%7==0?0xff:i%7==1?2:1;
        costs[cell]=i%7==2?100:i%7==3?99:1;
    }
};
struct Plan {
    U type,members,category,move,path,kind;
    bool known,observer,limits,ignore;
    float position[3];
    explicit Plan(U i) {
        constexpr U types[]={24,10,2,4,12,13,17,18,20,9,1,24,10};
        type=types[i%13];
        members=(i/3)%3;
        category=(i/5)%6;
        move=i%11;
        constexpr U paths[]={1,5,7,1};
        path=paths[(i/7)%4];
        kind=i%8==0?0:i%8<5?1:2;
        known=i%9!=7;
        observer=i%11==8;
        limits=i%11==9;
        ignore=i%11==10;
        position[0]=i%23==11?256.75f:22.5f;
        position[1]=4;
        position[2]=18.5f;
    }
};
template<class Driver,class Rules> void Run(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Plan p(i);
        grids.Apply(i);
        Driver fixture(grids,rules);
        Show(i);Show(p.type);
        fixture.Query(p);
        std::putchar('\n');
    }
}
} // namespace userretarget
