#pragma once
#include "GameRulesImpl.h"
#include "LuaTable.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
// Named blueprint definitions keep a raw, lowercase map key and construct
// the object with a separately normalized RResId. A duplicate updates the
// original object and retains its ordinal as well as omitted fields.
struct RuleEntry {
    RRuleGameRulesImpl& rules;
    LuaObject table;
    std::string key;

    RuleEntry(RRuleGameRulesImpl& owner,lua_State* L) : rules(owner),table(L,1) {
        auto id=LuaRawField(table,"BlueprintId");
        if (!id.Push()) throw LuaRuntimeError("missing BlueprintId");
        const char* value=LuaArgument(id.State(),-1).ToString();
        if (!value) {
            lua_pop(id.State(),1);
            throw LuaRuntimeError("expected a BlueprintId");
        }
        key=gpg::STR_ToLower(value);
        lua_pop(id.State(),1);
    }

    template<class T> T& GetOrAdd(BlueprintIndex<T>& index) {
        auto found=index.find(key);
        if (found!=index.end()) return *found->second;
        RResId id(key.c_str());
        auto object=std::make_unique<T>(id.mName,&rules);
        if constexpr (std::is_same_v<T,RAbilityBlueprint>) {                  // 0x5aedf1
            object->mRules=&rules;
            object->mResourceId=id;
        }
        auto [it,inserted]=index.emplace(key,object.get());
        if (inserted) {
            // RBlueprint's constructor obtains the next ordinal before this push.
            try {
                rules.mBlueprints.push_back(std::move(object));
            } catch (...) {
                index.erase(it);
                throw;
            }
        }
        return *it->second;
    }

    template<class T> void Apply(BlueprintIndex<T>& index,const char* format) {
        gpg::LogContext context(gpg::STR_Printf(format,key.c_str()).c_str());
        rules.ApplyBlueprint(GetOrAdd(index),table);
    }
};
} // namespace Moho
