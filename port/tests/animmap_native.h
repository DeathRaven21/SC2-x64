#pragma once
#include "../src/moho/UnitAnimationMap.h"
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Unit.h"
#include "animmap_fixture.h"

namespace animmap {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { std::abort(); }
    RRawAnimBlueprint one{"one",this},two{"two",this},three{"three",this};
    RAnimPackBlueprint pack{"pack",this};
    Rules() { pack.mRawAnimEntries.push_back({"three",1,&three}); }
    RAnimPackBlueprint* FindAnimPack(const RResId& id) override {
        TraceKey('P',id.mName);return IsPack(id.mName)?&pack:nullptr;
    }
    RRawAnimBlueprint* FindRawAnim(const RResId& id) override {
        TraceKey('R',id.mName);
        U n=Raw(id.mName);return n==1?&one:n==2?&two:nullptr;
    }
};
struct Native {
    Rules rules;
    Unit owner;
    UnitAnimationMap map;
    explicit Native(U):map(&owner) { Check(map.mOwner==&owner); }
    void Declare(const char* k) { map.Declare(k); }
    void Clear(const char* k,U l) { map.Clear(k,l); }
    void All(U l) { map.Clear(l); }
    void Bind(const char* k,const char* v,U l) { map.Bind(k,v,l,rules); }
    void Trace(const char* key) {
        auto* p=map.Find(key);
        Check(p==static_cast<const UnitAnimationMap&>(map).Find(key));
        auto* a=map.Select(key,nullptr);
        std::printf("%u%u%u%u ",U(map.mEntries.size()),p?U((*p)[0].mKind):9,
                    p?U((*p)[1].mKind):9,a==&rules.one?1:a==&rules.two?2:a==&rules.three?3:0);
    }
};
} // namespace animmap
