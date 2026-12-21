#include "unitcatalog_fixture.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/LuaBinder.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"

namespace unitcatalog {
using namespace Moho;
struct Driver {
    Environment env;
    RRuleGameRulesImpl catalog{env.L};
    std::vector<unsigned char> converted;
    Driver() {
        LuaInitGroups groups;
        auto& floors=catalog.mFootprints;
        CScrLuaBinder spec(groups.core,floors.Binding(),"<global>",nullptr,&floors);
        groups.core.Apply(env.L);
        Check(!env.vm.Run("__blueprints={}","@fixture"));
    }
    void Footprints() {
        lua_setglobal(env.L,"tiles");
        Check(!env.vm.Run("SpecFootprints(tiles)","@fixture"));
    }
    void AddWeapon(const std::string& key) {
        auto w=std::make_unique<RWeaponBlueprint>(key,&catalog);
        Check(w->mBlueprintOrdinal==int(catalog.mBlueprints.size()));
        lua_getglobal(env.L,"__blueprints");
        lua_pushvalue(env.L,-2);
        lua_rawseti(env.L,-2,w->mBlueprintOrdinal);
        lua_pop(env.L,1);
        converted.push_back(env.Apply(gpg::REF_MakeDynamic(w.get())));
        Check(catalog.mWeapons.emplace(key,w.get()).second);
        catalog.mBlueprints.push_back(std::move(w));
    }
    void Link() { Check(catalog.mWeapons.size()==catalog.mBlueprints.size()); }
    std::string Unit(const std::string& id) {
        RUnitBlueprint unit(id,&catalog);
        auto ref=gpg::REF_MakeDynamic(&unit);
        Check(env.Apply(ref));
        entitytest::trace.clear();
        unit.PostLoad(entitytest::host,entitytest::cache);
        auto result=U32(unsigned(unit.mResolvedWeapons.size()));
        for (auto* weapon:unit.mResolvedWeapons) {
            Check(catalog.AtOrdinal(weapon->mBlueprintOrdinal)==weapon);
            auto args=weapon->GetLuaObject(env.L);
            Check(args.Push());
            result+=U32(weapon->mBlueprintOrdinal)+U32(converted.at(weapon->mBlueprintOrdinal));
            result+=bpdata::Text(bpdata::Export(env.L,-1));
            lua_pop(env.L,1);
        }
        result+=unitbp::Bytes(unit.mFootprint)+unitbp::Bytes(unit.mAltFootprint);
        return result+env.Snapshot(ref);
    }
};
} // namespace unitcatalog

int main(int argc,char** argv) {
    entitytest::Register();
    Moho::UNIT_RegisterBlueprintReflection();
    Moho::WEAPON_RegisterReflection();
    gpg::SER_RunHelpers();
    int result=unitcatalog::Run<unitcatalog::Driver>(argc,argv);
    entitytest::Shutdown();
    return result;
}
