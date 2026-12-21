#include "RuleBindings.h"
#include "RuleEntry.h"
#include "SkirmishBlueprint.h"

namespace Moho {
namespace {
template<class T> void Load(RRuleGameRulesImpl& rules,lua_State* L,BlueprintIndex<T>& index,const char* format) {
    RuleEntry input(rules,L);
    gpg::LogContext context(gpg::STR_Printf(format,input.key.c_str()).c_str());
    auto& item=input.GetOrAdd(index);
    rules.ApplyBlueprint(item,input.table);
    if constexpr (std::is_base_of_v<RAiSkirmishItemBlueprint,T>) item.ParseConditions(rules);
    else if constexpr (std::is_same_v<T,RAiSkirmishResponseBlueprint>) item.LoadResponseData(input.table);
}

void Engineer(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5af060
    Load(rules,L,rules.mSkirmishEngineers,"Initializing skirmish engineer blueprint for %s");
}
void Factory(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5af500
    Load(rules,L,rules.mSkirmishFactories,"Initializing skirmish factory blueprint for %s");
}
void Form(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5af9a0
    Load(rules,L,rules.mSkirmishForms,"Initializing skirmish form blueprint for %s");
}
void Response(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b02d0
    Load(rules,L,rules.mSkirmishResponses,"Initializing skirmish response blueprint for %s");
}
void Base(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b0770
    Load(rules,L,rules.mSkirmishBases,"Initializing skirmish Base blueprint for %s");
}
void Archetype(RRuleGameRulesImpl& rules,lua_State* L) { // 0x5b0c00
    Load(rules,L,rules.mSkirmishArchetypes,"Initializing skirmish Archetype blueprint for %s");
}
}

const LuaBinding RuleSkirmishBindings[6]{
    {"RegisterAiSkirmishEngineerBlueprint",
     "RegisterAiSkirmishEngineerBlueprint { spec } - define skirmish properties ",RuleBinding<Engineer>},
    {"RegisterAiSkirmishFactoryBlueprint",
     "RegisterAiSkirmishFactoryBlueprint { spec } - define skirmish properties ",RuleBinding<Factory>},
    {"RegisterAiSkirmishFormBlueprint",
     "RegisterAiSkirmishFormBlueprint { spec } - define skirmish properties ",RuleBinding<Form>},
    {"RegisterAiSkirmishResponseBlueprint",
     "RegisterAiSkirmishResponseBlueprint { spec } - define skirmish properties ",RuleBinding<Response>},
    {"RegisterAiSkirmishBaseBlueprint",
     "RegisterAiSkirmishBaseBlueprint { spec } - define skirmish properties ",RuleBinding<Base>},
    {"RegisterAiSkirmishArchetypeBlueprint",
     "RegisterAiSkirmishArchetypeBlueprint { spec } - define skirmish properties ",RuleBinding<Archetype>}
};

void RegisterRuleSkirmish(lua_State* state) {
    SKIRMISH_RegisterReflection();
    RegisterLuaBindings(state,RuleSkirmishBindings,6,nullptr);
}
} // namespace Moho
