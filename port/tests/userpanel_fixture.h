#pragma once
#include "worldcontext_fixture.h"

namespace worldselect {
// Keep the player table, a unit previously attached by a script, and a unit
// that enters the published set after the UI has already been initialized.
constexpr const char* initPanel=R"lua(
commander={tag='primary'}
other={GetPosition=function() return {91,92,93} end}
)lua";

struct PanelCase {
    U army,id;
    int count[3][3];
    float health,maximum,buildRate,repairRate,fuel,work;
    unsigned abilities;
    Plan setup;
    explicit PanelCase(U i):setup(i) {
        army=i%7==5?255u:i%5;
        id=(army<<20)|(12+i)|((i&1)<<31);
        for (U f=0;f<3;f++) for (U t=0;t<3;t++) count[f][t]=int((i*31+f*9+t)%113)-2;
        health=float(i%32)*0.25f;
        maximum=16.f+float(i%64);
        buildRate=float(i%23)*1.25f;
        repairRate=float(i%19)*3.5f;
        fuel=float(i%9)*0.125f;
        work=float(i%17)*0.0625f;
        abilities=(i/3)%3;
        for (U j=0;j<3;++j) {
            auto& u=setup.units[j];
            u.category=(i+j)%4;
            u.selected=u.factory=false;
            u.dead=i%13==9;
            u.position[0]=float(i%27)+2.5f;
            u.position[1]=-4.25f;
            u.position[2]=16.f-float(i%29);
            u.queued=true;
            u.orders[0]=1;
            u.count=i%7==6;
        }
    }
};
constexpr const char* panelScript=R"lua(
local u=commander
local id=u:GetUnitId()
local b=u:GetBlueprint()
local resultFields={}
local function add(v)
    table.insert(resultFields,tostring(v))
end
add(u.tag)
add(id)
add(type(u:GetEntityId()))
add(u:GetEntityId())
add(b.BlueprintId)
add(b==GetUnitBlueprintByName(id))
add(GetUnitBlueprintByName('nonesuch')==nil)
add(u:IsAutoMode())
add(u:IsAutoSurfaceMode())
add(u:IsRepeatQueue())
add(u:IsInCategory("TRANSPORTFOCUS"))
add(u:IsInCategory("TRANSPORTATION"))
add(u:IsInCategory("transportation"))
add(u:IsInCategory("NOENTRY"))
add(u:GetHealth())
add(u:GetMaxHealth())
add(u:GetBuildRate())
add(u:GetRepairRate())
add(u:IsDead())
add(u:IsIdle())
add(u:GetCreator()==other)
add(u:GetCreator()==nil)
add(other:GetPosition()[1])
local pos=u:GetPosition()
add(pos[1])
add(pos[2])
add(pos[3])
add(u:GetArmy())
add(u:GetFuelRatio())
add(u:GetWorkProgress())
local m=u:GetMissileInfo()
for _,k in ipairs({
    "tacticalSiloBuildCount","tacticalSiloStorageCount","tacticalSiloMaxStorageCount",
    "antiNukeSiloBuildCount","antiNukeSiloStorageCount","antiNukeSiloMaxStorageCount",
    "nukeSiloBuildCount","nukeSiloStorageCount","nukeSiloMaxStorageCount"
}) do add(m[k]) end
add(u:IsAbilityEnabled("AiM"))
add(u:IsAbilityEnabled("absent"))
local c=categories.TRANSPORTATION
add(EntityCategoryContains(c,u))
add(EntityCategoryContains(c,'truck'))
add(EntityCategoryContains(c,'beacon'))
local parsed=ParseEntityCategory("TRANSPORTATION + UNITLAUNCHER")
for _,category in ipairs({c,parsed,ParseEntityCategory("UNITLAUNCHER")}) do
    add(EntityCategoryContains(category,'launcher'))
    for _,list in ipairs({{commander,other,last,commander},{"truck","TRUCK","beacon","absent","truck"},
                          {other,"launcher",commander,"TRUCK","launcher","absent"},{}}) do
        for _,filter in ipairs({EntityCategoryFilterDown,EntityCategoryFilterOut}) do
            local filtered=filter(category,list)
            add(#filtered)
            for _,item in ipairs(filtered) do
                add(type(item)=="string" and item or item==commander and "A" or item==other and "B" or "C")
            end
        end
    end
end
add(last:GetUnitId())
result=table.concat(resultFields," ")
)lua";
} // namespace worldselect
