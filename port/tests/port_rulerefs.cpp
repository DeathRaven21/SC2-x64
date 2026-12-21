#include "rulerefs_fixture.h"
#include "../src/moho/CategoryMap.h"
#include "../src/moho/FootprintBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace rulerefs {
using namespace Moho;
using namespace gpg;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Driver {
    Rules rules;
    void CheckRefs(U i) {
        SRuleFootprintsBlueprint footprints;
        auto* fp=(i&1) ? &footprints : nullptr;
        auto f=REF_MakeDynamic(fp);
        Verify(f.mObj==fp && f.mType==RTYPE_Of<SRuleFootprintsBlueprint>());
        EntityCategory category;
        auto* cat=(i&2) ? &category : nullptr;
        auto c=REF_MakeDynamic(cat);
        Verify(c.mObj==cat && c.mType==RTYPE_Of<EntityCategory>());
        {
            CategoryMap tree(&rules);
            for (U k=0;k<i%9;++k) tree.Add("category_"+std::to_string(k),k+32);
            std::printf("%u ",unsigned(tree.Entries().size()));
        }
        ScriptState vm;
        for (auto name:{"a","b"}) {
            auto meta=LuaRefMetatable(vm.Get());
            Verify(lua_gettop(vm.Get())==1 && meta.Type()==LUA_TTABLE && meta.Push());
            lua_setglobal(vm.Get(),name);
        }
        Verify(!vm.Run("assert(a~=b and a.__index==a and b.__index==b and a.__gc==b.__gc)","@fixture"));
    }
    void Write(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned({&rules,RTYPE_Of<RRuleGameRules>()});
        RRef owner{};
        WriteGameRules(a,(i&1) ? &rules : nullptr,&owner);
        WriteGameRules(a,(i&2) ? &rules : nullptr,&owner);
    }
    void Read(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister({&rules,RTYPE_Of<RRuleGameRules>()});
        RRef owner{};
        auto* first=ReadGameRules(a,&owner);
        auto* second=ReadGameRules(a,&owner);
        Verify(first==((i&1) ? &rules : nullptr) && second==((i&2) ? &rules : nullptr));
        std::printf(" %u%u",bool(first),bool(second));
    }
};
}
int main(int argc,char** argv) {
    Moho::ENTITYCATEGORY_RegisterReflection();
    Moho::FOOTPRINT_RegisterReflection();
    gpg::SER_RunHelpers();
    gpg::RTYPE_Register(&typeid(rulerefs::Rules),gpg::RTYPE_Of<Moho::RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
    return rulerefs::Run<rulerefs::Driver>(argc>1 ? std::atoi(argv[1]) : 128,"rulerefs64.tmp");
}
