#include "../src/moho/SimArmyReflect.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/GameRules.h"
#include "blueprint_types.h"
#include "simarmy_fixture.h"
#include <windows.h>

namespace simarmy {
using namespace Moho;
using namespace gpg;
static RType* type;
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Army first,second;
    Rules rules;
    static void Register() {
        ARMY_RegisterSim();
        SER_RunHelpers();
        type=bptest::Describe<SimArmy>();
        RTYPE_Register(&typeid(Army),type);
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>());
    }
    static void Finish() {}
    void Write(FILE* file,U i) {
        first.mConstant.mIndex=i;
        first.mVariable.mPersonality=Name(i);
        first.mVariable.mSets[0].Add(i+5);
        first.mVariable.mCategories[0].mHelper.mRules=&rules;
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        w.PreRegisterOwned(REF_MakeDynamic<RRuleGameRules>(&rules));
        auto ref=REF_MakeDynamic<SimArmy>(&first);
        w.PreRegisterOwned(ref);
        Require(REF_UpcastStatic(ref,type).mObj==&first);
        Require(REF_UpcastStatic(ref,RTYPE_Of<IArmy>()).mObj==static_cast<IArmy*>(&first));
        if (!(i%3)) w.Write(type,&first,nullptr);
        else type->mSerSave(&w,&first,0,nullptr);
        RRef owner{};
        for (auto* p:{&first,static_cast<Army*>(nullptr),&first})
            Require(&WriteSimArmy(w,p,&owner)==&w);
    }
    void Read(FILE* file,U i) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        r.PreRegister(REF_MakeDynamic<RRuleGameRules>(&rules));
        r.PreRegister(REF_MakeDynamic<SimArmy>(&second));
        if (!(i%3)) r.Read(type,&second,nullptr);
        else type->mSerLoad(&r,&second,0,nullptr);
        RRef owner{};
        SimArmy* decoded=nullptr;
        for (auto* p:{&second,static_cast<Army*>(nullptr),&second})
            Require(&ReadSimArmy(r,decoded,&owner)==&r && decoded==p);
        Require(second.mConstant.mIndex==i && second.mVariable.mCategories[0].mHelper.mRules==&rules);
        Require(second.mVariable.mPersonality==Name(i) && second.mVariable.mSets[0].Contains(i+5));
    }
};
} // namespace simarmy

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return simarmy::Cases<simarmy::Native>(argc>1 ? std::atoi(argv[1]):128,"simarmy64.tmp");
}
