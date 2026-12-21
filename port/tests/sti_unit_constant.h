#pragma once
#include "sti_unit_info.h"
#include "stiunitconstant_fixture.h"
#include "../src/moho/STIUnitConstant.h"
#include "../src/moho/UnitBlueprint.h"

namespace unit64 {
using Attributes=UnitAttributes;
struct AttributesSetup {
    Setup& info;
    struct Catalog final : Setup::RuleSet {
        RUnitBlueprint* object=nullptr;
        int lookups=0;
        RUnitBlueprint* FindUnit(const RResId& name) override {
            ++lookups;
            Check(name.mName=="test-unit");
            return object;
        }
    } catalog;
    RUnitBlueprint unit;
    gpg::RType* attr{};
    explicit AttributesSetup(Setup& s):info(s),unit("test-unit",&catalog) {
        STI_RegisterUnitConstants();
        STI_RegisterUnitConstants();
        gpg::SER_RunHelpers();
        gpg::RTYPE_Register(&typeid(Catalog),gpg::RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        catalog.object=&unit;
        attr=CheckType<Attributes>();
    }
    template<class T> static gpg::RType* CheckType() {
        auto* t=gpg::RTYPE_Of<T>();
        Check(t && t->mSize==sizeof(T) && t->mSerLoad && t->mSerSave);
        for (auto fn:t->mFuncs) Check(!fn);
        std::printf("%s %d\n",t->GetName(),t->mVersion);
        return t;
    }
    void Bind(gpg::WriteArchive& a) { a.PreRegisterOwned(gpg::REF_MakeDynamic(static_cast<RRuleGameRules*>(&catalog))); }
    void Bind(gpg::ReadArchive& a) { a.PreRegister(gpg::REF_MakeDynamic(static_cast<RRuleGameRules*>(&catalog))); }
    void Fill(Attributes& v,U i) {
        unitconstant::Input s(i);
        info.FillCategory(v.mCategory,i,7);
        v.mBlueprint=s.blueprint ? &unit:nullptr;
        v.mValues=s.values;
        v.mUnknownA4=s.number;
        v.mCommandCaps=ERuleBPUnitCommandCaps(s.command);
        v.mToggleCaps=ERuleBPUnitToggleCaps(s.toggle);
        v.mFireState=EFireState(s.fire);
        v.mUnknownB4=s.flags[0]; v.mUnknownB5=s.flags[1]; v.mUnknownB6=s.flags[2];
    }
    void Verify(Attributes& v,U i) {
        Check(!v.mBlueprint || v.mBlueprint==&unit);
        info.VerifyCategory(v.mCategory,i,7);
        unitconstant::Verify(i,bool(v.mBlueprint),v.mValues,v.mUnknownA4,v.mCommandCaps,
                             v.mToggleCaps,v.mFireState,v.mUnknownB4,v.mUnknownB5,v.mUnknownB6);
    }
};
} // namespace unit64
