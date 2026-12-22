#pragma once
#include "userlist_fixture.h"

namespace userlist {
struct Choice {
    U i;
    U Allowed() const { return (i*173u)>>4&7; }
    bool Dead(U j) const { return (i>>(j+4))&1; }
    bool Disabled(U j) const { return ((i+19u)*13u)>>(j+3)&1; }
    bool Active() const { return i%17!=5; }
};

constexpr const char* extraInit=R"lua(
local mode={}
function mode.StartCommandMode(name,data)
    result=result..(name=='order' and data.name=='RULEUCC_Transport' and '+' or '?')
end
function mode.EndCommandMode(cancel)
    result=result..(cancel==false and '-' or '?')
end
function import(path)
    if path=='/lua/ui/game/commandmode.lua' then return mode end
    return {}
end
function count(...)
    result=result..select('#',...)
end
)lua";

constexpr const char* normalSelect=R"lua(
result=''
local first=SelectUnits({a})
result=result..listtext(first)..listtext(GetSelectedUnits())
count(AddSelectUnits({b,c,b}))
result=result..listtext(GetSelectedUnits())
count(AddSelectUnits(false))
count(AddSelectUnits({}))
count(AddSelectUnits({a}))
result=result..listtext(GetSelectedUnits())
)lua";
constexpr const char* passengerSelect=R"lua(
result=''
count(AddToSessionExtraSelectList(a))
count(AddToSessionExtraSelectList(a))
count(AddToSessionExtraSelectList(c))
count(RemoveFromSessionExtraSelectList(b))
count(RemoveFromSessionExtraSelectList(c))
)lua";
constexpr const char* passengerClear=R"lua(
count(RemoveFromSessionExtraSelectList(b))
count(ClearSessionExtraSelectList())
count(ClearSessionExtraSelectList())
count(RemoveFromSessionExtraSelectList(a))
count(AddToSessionExtraSelectList(b))
)lua";
constexpr const char* passengerAbsent=R"lua(
result=''
count(AddSelectUnits({a,b,c}))
count(AddToSessionExtraSelectList(a))
count(RemoveFromSessionExtraSelectList(a))
count(ClearSessionExtraSelectList())
)lua";
} // namespace userlist
