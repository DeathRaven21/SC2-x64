#pragma once
#include <string>

namespace platoonlua {
inline std::string UnitName(unsigned i) { return "u"+std::to_string(i); }
inline std::string GroupName(unsigned i) { return "p"+std::to_string(i); }
inline std::string Init(unsigned units,unsigned groups) {
    std::string script=R"lua(
brain,other,result={},{},""
local meta={__index=moho.platoon_methods}
expired=setmetatable({},meta)
)lua";
    for (unsigned j=0;j<units;++j)
        script+=UnitName(j)+"={id="+std::to_string(j)+"}\n";
    for (unsigned j=0;j<groups;++j)
        script+=GroupName(j)+"=setmetatable({id="+std::to_string(j)+"},meta)\n";
    return script;
}
} // namespace platoonlua
