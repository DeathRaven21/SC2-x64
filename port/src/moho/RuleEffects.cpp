#include "RuleBindings.h"
#include "GameRulesImpl.h"
#include "LuaReflect.h"
#include "gpg/Hash.h"
#include "gpg/Log.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
template<class T>
void LoadEffect(RRuleGameRulesImpl& rules,lua_State* L,RuleEffectIndex<T>& index,const char* type) {
    // The effects use LuaStackObject raw indexing (0x5181b0). Their key
    // is the hash of the resolved string before RResId slash normalization.
    lua_pushliteral(L,"BlueprintId");
    lua_rawget(L,1);
    const char* id=LuaArgument(L,-1).ToString();
    if (!id) throw LuaRuntimeError("missing effect BlueprintId");
    auto name=gpg::STR_ToLower(id);
    lua_pop(L,1);
    rules.ResolveName(name);
    auto key=gpg::HashBytes(name.data(),unsigned(name.size()));
    gpg::LogContext context(gpg::STR_Printf("Initializing %s blueprint for %s",type,name.c_str()).c_str());
    auto pos=index.find(key);
    if (pos!=index.end()) {
        pos->second->Reset();
    } else {
        auto entry=std::make_unique<T>();
        entry->mSpec=&rules;
        entry->mBlueprintId.Assign(name.c_str());
        pos=index.Adopt(key,std::move(entry)).first;
    }
    // These are independent of the ordinal catalog and __blueprints.
    REF_FromLua(LuaObject(L,1),gpg::REF_MakeDynamic(pos->second),true);
}

void Trail(RRuleGameRulesImpl& rules,lua_State* L) {                          // 0x5ae900 / 0x5cf270
    LoadEffect(rules,L,rules.mTrails,"trail emitter");
}
void Emitter(RRuleGameRulesImpl& rules,lua_State* L) {                        // 0x5ae9b0 / 0x5cf540
    LoadEffect(rules,L,rules.mEmitters,"particle emitter");
}
void Beam(RRuleGameRulesImpl& rules,lua_State* L) {                           // 0x5aea60 / 0x5cf810
    LoadEffect(rules,L,rules.mBeams,"beam effect");
}
}

const LuaBinding RuleEffectBindings[3]{
    {"RegisterTrailEmitterBlueprint","TrailEmitterBlueprint { spec } - define a polytrail emitter",RuleBinding<Trail>},
    {"RegisterEmitterBlueprint","EmitterBlueprint { spec } - define a particle emitter",RuleBinding<Emitter>},
    {"RegisterBeamBlueprint","BeamBlueprint { spec } - define a beam effect",RuleBinding<Beam>}
};
} // namespace Moho
