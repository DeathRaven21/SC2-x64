#include "CustomAINames.h"
#include "CustomAIOptions.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "SharedRandom.h"
#include <iterator>
extern "C" {
#include <lua.h>
}

namespace Moho::UICustomAI {
NameFlags& PlayerNames::Group(int id) {
    return OptionSlot<16>(names,id);
}

void PlayerNames::Load(lua_State* state) {
    static constexpr const char* keys[]={"uef","cybran","illuminate"};
    for (int id=0;id<3;++id) {
        NameFlags flags;
        auto data=LuaImportedField(state,"/lua/ui/lobby/aiNames.lua","ainames");
        for (LuaTableIterator it(LuaRawField(data,keys[id]));it;++it) {
            if (!it.Value().Push()) continue;
            const char* value=lua_tostring(state,-1);
            if (value) OptionSlot<32>(flags,value)=false;
            lua_pop(state,1);
        }
        Group(id)=flags;
    }
}

std::string PlayerNames::Pick(int id,const RandomIndex& random) {
    // The original takes up to 100 draws, even for an empty faction or
    // when every name has already been assigned.
    for (unsigned attempt=0;attempt<100;++attempt) {
        auto count=static_cast<unsigned>(Group(id).size());
        auto index=random?random(count):SharedRandom::Get().Integer(count);
        auto& flags=Group(id);
        if (index>=flags.size()) continue;
        auto pos=flags.begin();
        std::advance(pos,index);
        if (!pos->second) {
            auto name=pos->first;
            pos->second=true;
            return name;
        }
    }
    return "AI_PLAYER";
}

void PlayerNames::Release(int id,const std::string& name) {
    auto& flags=Group(id);
    auto pos=flags.find(name);
    if (pos!=flags.end()) pos->second=false;
}
} // namespace Moho::UICustomAI