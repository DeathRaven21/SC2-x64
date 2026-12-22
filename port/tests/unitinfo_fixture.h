#pragma once
#include "unitqueries_fixture.h"

namespace worldselect {
inline std::string InfoScript(QueryCase p) {
    std::string out="local seed="+std::to_string(p.i);
    return out+R"lua(
local values={}
local function add(x) values[#values+1]=tostring(x) end
local function show(t)
  if not t then add("absent") return end
  add(t.Name) add(t.Type) add(t.Value)
  if t.Children then
    local keys={}
    for k in pairs(t.Children) do keys[#keys+1]=k end
    table.sort(keys)
    for _,k in ipairs(keys) do show(t.Children[k]) end
  end
end
show(a:GetStat("Missing"))
show(a:GetStat("Meter_Hits",seed-2.25))
show(a:GetStat("Meter_Hits"))
show(a:GetStat("Meter_Target","default"))
show(a:GetStat("Meter_Target",nil))
show(a:GetStat("Meter",nil))
show(a:GetStat("Meter_Hits","still int"))
show(a:GetStat("Meter_New","123"))
local u=({a,b,c})[math.mod(seed,3)+1]
local text=string.rep("x",math.mod(seed,48))
add(select("#",u:ProcessInfo("Assist",text)))
add(select("#",c:ProcessInfo(seed,7)))
add(select("#",a:SetCustomName(text)))
add(select("#",b:SetCustomName(seed)))
add(a:GetCustomName())
for _,range in ipairs({false,true}) do
  local ok,message=pcall(a.CanAttackTarget,a,u,range)
  add(ok)
  add(ok and tostring(message) or string.find(message,"Incorrect type of game object",1,true)~=nil)
end
result=table.concat(values," ")
)lua";
}
} // namespace worldselect
