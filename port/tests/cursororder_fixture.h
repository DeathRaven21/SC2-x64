#pragma once
#include "worldcontext_fixture.h"

namespace worldselect {
constexpr const char* cursorScript=R"lua(
__blueprints={}
local function read()
    local point=GetMouseWorldPos()
    local action=widget:GetRightMouseButtonOrder()
    result=result..' '..table.concat({
        tostring(action),tostring(widget:GetJoystickAButtonOrder()),tostring(widget:HasHighlightCommand()),
        tostring(widget:ShowConvertToPatrolCursor()),
        tostring(widget:UICheckSelectionPathableState()),
        tostring(UseGamepad()),tostring(UICommandsHasFocus()),
        point[1],point[2],point[3],actor:GetBlueprint().BlueprintId,
        tostring(EntityCategoryContains(transport,actor)),
        tostring(EntityCategoryContains(transport,"truck")),
        tostring(EntityCategoryContains(transport,"beacon"))
    },' ')
end
read()
)lua";
} // namespace worldselect
