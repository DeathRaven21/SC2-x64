#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/GameRules.h"
#include "abilitybp_fixture.h"
#include <fcntl.h>
#include <io.h>
#include <memory>

namespace abilitybp {
using namespace Moho;
using bpdata::Check;
struct Spec : ISpec {
    int serial=0;
    int NextBlueprintOrdinal() override { return ++serial; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Driver {
    ScriptState vm;
    lua_State* L=vm.Get();
    Spec spec;
    std::unique_ptr<RAbilityBlueprint> bp;
    gpg::RType* type=gpg::RTYPE_Of<RAbilityBlueprint>();
    void Metadata() {
        Check(type && unsigned(type->mSize)==sizeof(RAbilityBlueprint));
        Check(type->mBases.size()==1 && type->mBases[0].mType==gpg::RTYPE_Of<RBlueprint>());
        Check(type->mSerSaveConstructArgs && type->mSerLoadConstruct && type->mFuncs[2]);
        std::puts(type->GetName());
        for (const auto& field:type->mFields) {
            unsigned rank=0;
            for (const auto& f:type->mFields) rank+=f.mOffset<field.mOffset;
            std::printf("%s %s %u %u %s\n",field.mName,field.mType->GetName(),rank,unsigned(field.mV),
                        field.mDesc ? field.mDesc : "");
        }
    }
    void Make(const std::string& name) {
        bp=std::make_unique<RAbilityBlueprint>(name,&spec);
        Check(bp->GetClass()==type && bp->GetDerivedObjectRef().mObj==bp.get());
        Check(gpg::REF_MakeDynamic(bp.get()).mType==type);
    }
    void Run(const std::string& src) { Check(!vm.Run(src,"@abilitybp") && !lua_gettop(L)); }
    bool Read(std::string& path,std::string& kind) {
        if (!bpdata::Read(stdin,L,path,kind)) return false;
        lua_setglobal(L,"input");
        return true;
    }
    void Load() {
        lua_getglobal(L,"input");
        LuaObject table(L,-1);
        lua_pop(L,1);
        bp->Load(table);
        Check(!lua_gettop(L));
    }
    void Trace() {
        auto mask=[](std::uint64_t m) { std::printf(" %08x%08x",unsigned(m>>32),unsigned(m)); };
        std::printf("%s %s %d",bp->mBlueprintId.c_str(),bp->mResourceId.mName.c_str(),bp->mBlueprintOrdinal);
        mask(bp->mEnableOnActivate);
        mask(bp->mDisableOnActivate);
        mask(bp->mEnableOnDeactivate);
        mask(bp->mDisableOnDeactivate);
        for (auto& condition:bp->mActivationConditions) mask(condition.mUnitStateMask);
        for (int k=-1;k<5;++k) std::printf(" %d",int(bp->HasCondition(EAbilityActivateConditionType(k))));
        Run("result=encode(input)");
        lua_getglobal(L,"result");
        std::printf(" %s\n",lua_tostring(L,-1));
        lua_pop(L,1);
    }
    void Drop() {
        bp.reset();
        Check(!RBlueprint::InstanceCount());
    }
};
} // namespace abilitybp
int main(int argc,char** argv) {
    if (argc>1 && std::string(argv[1])=="--input") _setmode(_fileno(stdin),_O_BINARY);
    Moho::ABILITY_RegisterReflection();
    gpg::SER_RunHelpers();
    return abilitybp::Run<abilitybp::Driver>(argc,argv);
}
