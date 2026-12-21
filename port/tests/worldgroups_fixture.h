#pragma once
#include "worldsnapshot_fixture.h"
#include <map>
#include <string>

namespace worldselect {
constexpr const char* groupScript=R"lua(
function LOC(s) return 'ui '..s end
local previous=import
local saved={}
local function ids(list)
    local output=''
    for i,u in ipairs(list or {}) do output=output..(u==a and 'a' or u==b and 'b' or u==c and 'c' or '?') end
    return output
end
function import(path)
    if path~='/lua/ui/game/selection.lua' then return previous(path) end
    return {
        ResetSelectionSets=function(groups)
            saved=groups
            result=result..'R'
            for _,name in ipairs({'1','friends','named group with spaces','stale'}) do
                result=result..'('..ids(groups[name])..')'
            end
        end,
        AddCurrentSelectionSet=function(name)
            local current=GetSelectedUnits() or {}
            result=result..'M'..name..'='..ids(current)
            for i,u in ipairs(saved[name] or {}) do u:RemoveSelectionSet(name) end
            saved[name]=current
            for i,u in ipairs(current) do u:AddSelectionSet(name) end
        end,
        ApplySelectionSet=function(name)
            result=result..'A'..name..'='..ids(saved[name])
            if saved[name] then SelectUnits(saved[name]) end
        end
    }
end
function inspectGroups()
    result=result..'['..ids(GetSelectedUnits())..':'..table.concat(a:GetSelectionSets(),',')
        ..';'..table.concat(b:GetSelectionSets(),',')..';'..table.concat(c:GetSelectionSets(),',')..']'
end
)lua";

using SavedGroups=std::multimap<U,std::string>;
inline void Message(const char* text) { std::printf("<%s>",text); }
template<class Driver,class Rules> void GroupTests(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        SnapshotPlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        d.Begin(p);
        d.Script(groupScript);
        SavedGroups groups;
        if (i%5) {
            groups.emplace(10,"stale");
            groups.emplace(13,"friends");
            groups.emplace(14,"named group with spaces");
            groups.emplace(13,"named group with spaces");
            groups.emplace(19,"1");
            for (U j=0;j<3;++j) if ((i>>j)&1) groups.emplace(12+j,"1");
            if (i%3==1) groups.emplace(12,"named group with spaces");
            if (i%7==1) groups.emplace(13,"friends");
        }
        d.Restore(groups);
        d.Script("inspectGroups()");
        d.Command("ui_makeselectionset 2");
        d.Command("UI_ApplySelectionSet friends");
        d.Command("UI_MakeSelectionSet 'active group with spaces'");
        d.Command("UI_ApplySelectionSet \"named group with spaces\"");
        d.Command("UI_ApplySelectionSet 1");
        d.Command("UI_ApplySelectionSet 'active group with spaces'");
        d.Command("UI_ApplySelectionSet 2");
        d.Command("UI_ApplySelectionSet stale");
        d.Command("UI_MakeSelectionSet too many");
        d.Command("UI_MakeSelectionSet");
        d.Command("UI_ApplySelectionSet");
        d.Command("UI_MakeSelectionSet none",false);
        d.Command("UI_ApplySelectionSet",false);
        d.ShowQueues();
        d.End();
        std::puts("");
    }
}
} // namespace worldselect
