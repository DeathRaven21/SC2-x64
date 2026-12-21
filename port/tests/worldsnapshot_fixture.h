#pragma once
#include "worldinput_fixture.h"

namespace worldselect {
constexpr const char* snapshotUnits=R"lua(
RegisterUnitBlueprint{BlueprintId='child',Categories={'MOBILE','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='producer',Categories={'FACTORY','STRUCTURE','PARALLELBUILDER','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='plant',Categories={'FACTORY','STRUCTURE','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='blocked',General={SelectionIgnoreChildren=true},Categories={'FACTORY','STRUCTURE'}}
)lua";

constexpr const char* snapshotScript=R"lua(
local oldImport=import
local function sets(u) return table.concat(u:GetSelectionSets(),',') end
function inspectSets()
    result=result..'['..sets(a)..';'..sets(b)..';'..sets(c)..']'
end
function import(path)
    if path~='/lua/ui/game/selection.lua' then return oldImport(path) end
    return {
        AddUnitToSelectionSet=function(name,u)
            result=result..'+'..name..(u==a and 'a' or u==b and 'b' or 'c')
                         ..(u:HasSelectionSet(name) and '1' or '0')
            if mutate then b:RemoveSelectionSet('z') end
            if duplicate then u:AddSelectionSet(name) end
            return u,name
        end
    }
end
gone:AddSelectionSet('empty')
gone:RemoveSelectionSet('empty')
assert(gone:HasSelectionSet('empty')==nil)
a:AddSelectionSet(2)
b:AddSelectionSet('z')
b:AddSelectionSet('Zoo')
b:AddSelectionSet('Zoo')
b:AddSelectionSet('very long selection group name')
c:AddSelectionSet('z')
c:AddSelectionSet('Zoo')
c:RemoveSelectionSet('z')
c:RemoveSelectionSet('missing')
assert(c:HasSelectionSet('Zoo') and not c:HasSelectionSet('z'))
inspectSets()
)lua";

struct SnapshotPlan : Plan {
    U trial;
    explicit SnapshotPlan(U i) : Plan(i),trial(i) {
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.category=j<2?j:(i%3==0?0:i%3==1?2:3);
            u.count=0;u.dead=false;u.queued=true;u.factory=false;
            u.selected=(i>>(j+2))&1;
        }
    }
    U Flags(U j,U frame) const { return 0x43210000+trial*101+j*13+frame; }
    U Builder(U j,U frame) const {
        constexpr U ids[]={13,13,14,94,13,0xf0000000,14,0xf0000008};
        return j?0xf0000000:ids[frame];
    }
    bool Flag(U j,U frame,U bit) const {
        if (bit==2) return frame>0 && frame<4 && (trial+j)%4!=0;
        if (bit==10) return frame==7 || (trial+j+frame)%3;
        return ((trial*19+frame*33+j*79)>>(bit%7))&1;
    }
    bool Pose(U j,U frame,U k) const { return frame<7 && ((trial+frame+2*j)>>(k+1)&1); }
    U Count(U j,U frame,U k) const { return frame==7 ? k+1 : (trial+frame*7+k*4+j)%12; }
    U Id(U j,U frame,U k,U i) const {
        return frame<7 && (i+trial)%7==4 ? 95 : 42+(i+frame+j+k)%4;
    }
};

template<class Driver,class Rules> void SnapshotTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        SnapshotPlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        d.Begin(p);
        d.Script(snapshotScript);
        if (i&1) d.Script("mutate=true");
        if (i&2) d.Script("duplicate=true");
        for (U frame=0;frame<8;++frame) {
            for (U j=0;j<3;++j) d.Step(p,frame,j);
            d.Script("inspectSets()");
        }
        d.ShowQueues();
        d.End();
        std::puts("");
    }
}
} // namespace worldselect
