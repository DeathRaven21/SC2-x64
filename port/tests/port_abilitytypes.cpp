#include "../src/moho/AbilityTypes.h"
#include "../src/moho/LuaReflect.h"
#include "../src/moho/ScriptState.h"
#include "abilitytypes_fixture.h"
extern "C" {
#include <lua.h>
}

namespace abilitytypes {
using namespace Moho;
static void Check(bool v) { if (!v) std::abort(); }
struct Driver {
    ScriptState vm;
    lua_State* L=vm.Get();

    template<class T> bool Visit(bool metadata) {
        auto* t=gpg::RTYPE_Of<T>();
        Check(t && t->mSize==sizeof(T));
        if (metadata) {
            Check(!t->mSerLoad && !t->mSerSave && t->mBases.empty());
            std::printf("%s %d\n",t->GetName(),t->mVersion);
            for (auto& f:t->mFields) {
                int rank=0;
                for (auto& g:t->mFields) rank+=g.mOffset<f.mOffset;
                Check(f.mOffset>=0 && f.mOffset+f.mType->mSize<=t->mSize);
                std::printf("%s %s %d %d %s\n",f.mName,f.mType->GetName(),rank,f.mV,f.mDesc);
            }
            return true;
        }
        T item;
        auto ref=gpg::REF_Make(&item);
        lua_getglobal(L,"input");
        LuaObject obj(L,-1);
        lua_pop(L,1);
        bool ok=REF_FromLua(obj,ref);
        Check(REF_ToLua(ref,L).Push());
        lua_setglobal(L,"output");
        Check(!lua_gettop(L));
        return ok;
    }

    bool Test(int k,bool metadata=false) {
        using Method=bool(Driver::*)(bool);
        static constexpr Method methods[]={
            &Driver::Visit<RAbilityBlueprintAI>,&Driver::Visit<RAbilityBlueprintAnimations>,
            &Driver::Visit<RAbilityBlueprintAbilityStateEvent>,&Driver::Visit<RAbilityBlueprintAbilityStateChange>,
            &Driver::Visit<RAbilityBlueprintActivationConditions>,&Driver::Visit<RAbilityBlueprintCommandEvent>,
            &Driver::Visit<RAbilityBlueprintCommands>,&Driver::Visit<RAbilityBlueprintEffectDefinition>,
            &Driver::Visit<RAbilityBlueprintEffects>,&Driver::Visit<RAbilityBlueprintResourceEvent>,
            &Driver::Visit<RAbilityBlueprintResource>,&Driver::Visit<RAbilityBlueprintUnitStateEvent>,
            &Driver::Visit<RAbilityBlueprintUnitStates>,&Driver::Visit<RAbilityBlueprintWeaponEvent>,
            &Driver::Visit<RAbilityBlueprintWeapons>,&Driver::Visit<RAbilityBlueprintNavigation>};
        return (this->*methods[k])(metadata);
    }
    void Metadata() {
        ABILITY_RegisterTypes();
        for (int k=0;k<16;++k) Test(k,true);
        ABILITY_RegisterTypes();
    }
    void Run(const std::string& src) { Check(!vm.Run(src,"@abilitytypes") && !lua_gettop(L)); }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string text=lua_tostring(L,-1);
        lua_pop(L,1);
        return text;
    }
};
} // namespace abilitytypes
int main(int argc,char** argv) {
    return abilitytypes::Run<abilitytypes::Driver>(argc>1 ? std::atoi(argv[1]) : 512);
}
