#pragma once
#include "platoon_order_fixture.h"
#include "platoonlua_fixture.h"

namespace platoonactions {
inline std::string Init() {
    return platoonlua::Init(porder::N,1)+R"lua(
local insert=table.insert
local inserts=0
table.insert=function(list,value)
    inserts=inserts+1
    insert(list,value)
end
function trace(list)
    if list==nil then result='none/'..inserts return end
    local seen={}
    result=table.getn(list)..'/'..inserts
    for i,item in ipairs(list) do
        result=result..':'..type(item)
        if item.id then result=result..item.id end
        if seen[item] then result=result..seen[item] end
        seen[item]=i
    end
end
)lua";
}
inline std::string ClassName(unsigned kind) {
    static const char* names[]={"Unassigned","Attack","Artillery","Guard","Support","Scout"};
    return kind<6 ? "'"+std::string(names[kind])+"'":"";
}
} // namespace platoonactions
