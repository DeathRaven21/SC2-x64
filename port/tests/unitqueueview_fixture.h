#pragma once
#include "worldselect_fixture.h"

namespace worldselect {
struct QueueViewCase {
    U i;
    Plan plan;
    explicit QueueViewCase(U n) : i(n),plan(n) {
        for (U j=0;j<3;++j) {
            auto& unit=plan.units[j];
            unit.selected=false;
            if (!j) {
                unit.queued=n%13!=0;
                unit.factory=n%5==0;
                unit.count=n%7==0 ? 0 : 1+n%4;
                for (U k=0;k<4;++k) unit.orders[k]=(n+k)%4;
            }
        }
        plan.types[0]=26;
        plan.types[1]=27;
        plan.types[2]=n%46;
        plan.types[3]=(n/7)%46;
    }
    U BP(U j) const { return plan.units[j].category; }
    U Parent(U j) const { return j==0 ? 11+i%5 : i%11==0 ? 16 : 12; }
    bool Member(U j) const { return i&(1u<<(j+2)); }
};
constexpr const char* queueViewScript=R"lua(
local t={}
local function add(v) t[#t+1]=tostring(v) end
for _,u in ipairs({a,b,c}) do
  add(u:HasUnloadCommandQueuedUp())
  local q=u:GetCommandQueue()
  add(q and #q or "missing")
  if q then
    for _,cmd in ipairs(q) do
      local n=0
      for _,v in pairs(cmd) do n=n+1 end
      add(n) add(cmd.type)
      for i=1,3 do add(cmd.position[i]) end
    end
  end
end
result=table.concat(t," ")
)lua";
} // namespace worldselect
