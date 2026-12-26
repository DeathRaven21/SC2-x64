#pragma once
#include "worldselect_fixture.h"
#include "worldcursor_fixture.h"
#include <vector>

namespace worldselect {
inline void Text(const char* name) { std::printf("%s ",name); }
inline void Terrain(std::uint16_t* samples) {
    for (U z=0;z<=side;++z)
        for (U x=0;x<=side;++x) samples[z*(side+1)+x]=256+5*x+3*z;
}
constexpr const char* dispatchRecords=R"lua(
RegisterUnitBlueprint{BlueprintId='lifter',Categories={'MOBILE','TRANSPORTATION','AIR'}}
RegisterUnitBlueprint{BlueprintId='ground',Physics={MotionType='RULEUMT_Land'},Categories={'MOBILE','LAND','RECLAIMABLE'}}
RegisterUnitBlueprint{BlueprintId='factory',Categories={'RALLYPOINT','STRUCTURE'}}
RegisterUnitBlueprint{BlueprintId='engineer',Physics={MotionType='RULEUMT_Land'},Categories={'MOBILE','LAND','REBUILDER'}}
RegisterUnitBlueprint{BlueprintId='teleporter',Physics={MotionType='RULEUMT_Air'},Categories={'MOBILE','AIR','TELEPORTATION'}}
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'TRANSPORTATION','AIR','AIRSTAGINGPLATFORM'}}
RegisterUnitBlueprint{BlueprintId='mobilefac',Physics={MotionType='RULEUMT_Land'},Categories={'MOBILE','LAND','RALLYPOINT','CARRIER'}}
RegisterUnitBlueprint{BlueprintId='plain',Categories={'POD','TELEPORTBEACON','FERRYBEACON'}}
)lua";
struct Event {
    U action,kind=1,modifiers,id;
    U input=0,secondInput=0,secondAction=0;
    bool reverse,controller,dragging,hasWorld,water,hidden,replaceLast;
    int target;
    bool underConstruction,load,neutral,observer;
    unsigned cargo;
    bool expired=false;
    float position[3],feedback[3]{121,2,55};
    float formation[6]{.5f,-.5f,.5f,.5f,1.25f,0.f};
    explicit Event(U i) {
        constexpr U actions[]{
            8,8,8,8,0x400000,0x400000,0x100,0x100,0x100,0x100,0x100,0x200,0x200,0x200,0x200,
            4,4,4,4,4,4,4,4,1,1,1,1,1,1,1,1,0x10,0x10,0x10,0x10,0x2000,0x2000,0x1000000,0x1000000,
            0x40,0x80,0x400,0x800,0x80000,0x800000,0x2,0x20,0x1000,
            0x4000,0x8000,0x10000,0x20000,0x40000,0x100000,0x200000,
            0x8000000,0x10000000,0x20000000,0x40000000,0x80000000
        };
        action=actions[i%(sizeof(actions)/sizeof(*actions))];
        if (i%89==32) kind=6;
        if (i%89==37) kind=7;
        if (i%89==41) kind=2;
        modifiers=((i/3)&7)|((i%13==4)?512:0);
        id=i%5<2?~0u:i%5==2?42:43;
        reverse=i%7<3;controller=i%3==1;
        dragging=i%4==1;hasWorld=i%14!=3;
        water=i%3!=1;
        hidden=i%7==3;
        replaceLast=i%4==1;
        target=i%5==0?-1:int((i/7)%3);
        underConstruction=(i/4)%3==0;
        load=(i/5)%3==1;
        cargo=(i%11<4)?1u<<((i/13)%3):0;
        neutral=action==0x200 && target==2 && (i/11)%2;
        observer=action==0x200 && (i/9)%2;
        position[0]=i%29==1?256.5f:22.5f;position[1]=4;position[2]=18.5f;
        formation[5]=i%11<4?.75f:0.f;
    }
};
template<class Driver,class Rules,class UI> void DispatchOrders(Rules rules,U n,UI& ui) {
    Data grids;
    std::vector<std::uint16_t> samples((side+1)*(side+1));
    Terrain(samples.data());
    for (U k=0;k<n+n/4;++k) {
        const U i=k<n?k:(k-n)*4+3;
        Plan p(i);
        Event event(i);
        // Active world units always own their primary queue.
        for (auto& u:p.units) u.queued=true;
        if (k>=n) {
            // Pair a press and a release in the same view. Only 6 replaces
            // on the first click, while 6 and 14 replace on the second.
            constexpr U actions[]{1,4,2,8};
            constexpr U codes[]{1,6,14};
            event.input=codes[(i/4)%3];
            event.secondInput=codes[(i/12)%3];
            event.kind=1;
            event.action=actions[(i/36)%3];
            event.secondAction=actions[(i/108)%4];
            event.replaceLast=event.action==4 || event.secondAction==4;
            event.target=i%7<3?2:-1;
            event.id=~0u;
            for (U j=0;j<3;++j) {
                p.units[j].selected=j<2 && i%11!=0;
                p.units[j].category=1;
                p.units[j].dead=false;
            }
        }
        if (event.action==0x200 && i%3!=1) {
            // Compare teleporter inclusion with a player, an observer,
            // an army-owned target and a target with the no-army prefix.
            p.units[0].category=1;p.units[0].dead=false;p.units[0].selected=true;
            p.units[1].selected=false;
            p.units[2].category=4;p.units[2].selected=false;p.units[2].dead=false;
            event.target=2;event.hidden=false;
            event.neutral=(i/5)%2;event.observer=(i/11)%2;
        }
        grids.Apply(i);
        Driver driver(grids,rules);
        driver.Apply(p);
        Show(i);
        driver.Dispatch(event,samples.data(),ui);
        std::putchar('\n');
    }

    // A former passenger has vanished. Test it alone, with another marked
    // passenger and with a dead passenger whose weak link still exists.
    for (U mode=0;mode<3;++mode) {
        Plan p(0);
        Event event(0);
        event.expired=true;
        event.cargo=mode?2u:0u;
        event.action=0x100;
        event.modifiers=0;
        event.target=-1;
        for (U j=0;j<3;++j) {
            auto& unit=p.units[j];
            unit.selected=j==0;
            unit.category=j==0?0:1;
            unit.dead=mode==2 && j==1;
            unit.queued=true;
            unit.count=0;
            unit.factory=false;
        }
        grids.Apply(0);
        Driver driver(grids,rules);
        driver.Apply(p);
        Show(n+n/4+mode);
        driver.Dispatch(event,samples.data(),ui);
        std::putchar('\n');
    }
    // The live window test queues three formation moves and clicks the
    // middle waypoint with Shift held. Include each possible click here
    // so the original produces both queue types and cursor confirmation.
    for (U clicked=0;clicked<3;++clicked) {
        Plan p(2);
        Event event(1);
        event.action=1; // RULEUCC_Move
        event.modifiers=1;
        event.id=42+clicked;
        event.target=-1;
        event.controller=event.reverse=event.dragging=event.replaceLast=false;
        event.water=event.hidden=event.underConstruction=event.load=false;
        event.cargo=0;
        for (U j=0;j<3;++j) {
            auto& unit=p.units[j];
            unit.category=1;
            unit.selected=j==0;
            unit.dead=unit.factory=false;
            unit.queued=true;
            unit.move=0;
            unit.path=1;
            unit.count=j==0?3:0;
            unit.orders[0]=0;unit.orders[1]=1;unit.orders[2]=2;
            p.types[j]=4; // UNITCOMMAND_FormMove
        }
        grids.Apply(2);
        Driver driver(grids,rules);
        driver.Apply(p);
        Text("click");Show(clicked);
        driver.Dispatch(event,samples.data(),ui);
        std::putchar('\n');
    }
}
} // namespace worldselect
