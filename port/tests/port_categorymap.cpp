#include "categorymap_fixture.h"
#include "../src/moho/CategoryMap.h"
#include "../src/moho/GameRules.h"

namespace catmaptest {
using namespace Moho;
struct Blueprint : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { std::abort(); }
    gpg::RRef GetDerivedObjectRef() override { std::abort(); }
};
struct Rules : RRuleGameRules {
    mutable Blueprint temp{"mapped",this};
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RBlueprint* AtOrdinal(int i) const override {
        temp.mBlueprintOrdinal=Resolve(i);
        return &temp;
    }
};
struct Native {
    Rules rules;
    CategoryMap map{&rules};
    void Add(const std::string& key,U id) {
        rules.temp.mBlueprintOrdinal=int(id);
        if (id&1) map.Add(key,rules.temp);
        else map.Add(key,id);
    }
    void Validate(const std::vector<std::string>& keys) {
        Check(map.Entries().size()==keys.size());
        for (auto& [name,value]:map.Entries()) Check(&map.Lookup(name)==&value);
        auto copy=map.Entries();
        auto first=++copy.begin();
        auto last=--copy.end();
        Check(copy.erase(first,last)==last && copy.size()==2);
    }
    void Print(const EntityCategory& c) {
        Show(c.mHelper.mRules==&rules,c.mSet.mFirstWord,c.mSet.mWords.begin(),c.mSet.mWords.end());
    }
    void Lookup(const std::string& key) { Print(map.Lookup(key)); }
    void Parse(const char* text) { Print(map.Parse(text)); }
};
} // namespace catmaptest

int main(int argc,char** argv) { return catmaptest::Run<catmaptest::Native>(argc,argv); }
