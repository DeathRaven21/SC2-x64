#include "../src/moho/ArmyVariableData.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/GameRules.h"
#include "gpg/Archive.h"
#include "blueprint_types.h"
#include "armyvariable_fixture.h"
#include <vector>
#include <stdexcept>

namespace armyvariable {
using namespace Moho;
using namespace gpg;
static RType *variableType,*armyType;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

struct Native {
    Rules rules;
    RAbilityBlueprint bp{"test",&rules};
    IArmy src,dst;
    SSTIArmyVariableData restored;
    std::vector<SSTIArmyVariableData> storage;
    static void Init() {
        ARMY_RegisterReflection();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        variableType=bptest::Describe<SSTIArmyVariableData>();
        armyType=bptest::Describe<IArmy>();
    }
    static void Finish() {
        Check(!RBlueprint::InstanceCount());
        std::vector<SSTIArmyVariableData> records;
        try {
            records.reserve(records.max_size()+1);
            Check(false);
        } catch (const std::length_error&) {
            Check(records.empty());
        }
    }
    Native() {
        restored.mUnknown10D=true;
        restored.mUnknown10E=true;
        restored.mCategories[0].mSet.Add(511);
        restored.mPersonality="overwritten by archive";
    }
    void Populate(const Sample& s) {
        auto& v=src.mVariable;
        src.mConstant.mIndex=s.i;
        src.mConstant.mArmyName="army";
        src.mConstant.mPlayerName=s.name;
        src.mConstant.mCivilian=s.Flag(0);
        s.Economy(&v.mEconomy);
        bool* flags[]{&v.mUnknown54,&v.mUnknownB8,&v.mUnknown10C,&v.mUnknown10D,&v.mUnknown10E,
                      &v.mUnknown10F,&v.mUnknown160};
        for (U k=0;k<7;++k) *flags[k]=s.Flag(1+k);
        BVIntSet* sets[]{&v.mSets[0],&v.mSets[1],&v.mSets[2],&v.mSetC0,
                          &v.mCategories[0].mSet,&v.mCategories[1].mSet};
        s.PopulateSets([&](U k,U id){sets[k]->Add(id);});
        v.mPlayerColor=s.Value(30);
        v.mPlayerColor2=s.Value(31);
        v.mArmyColor=s.Value(32);
        v.mPersonality=s.name;
        v.mFaction=int(s.Value(33));
        v.mCategories[0].mHelper.mRules=s.i&1?&rules:nullptr;
        v.mCategories[1].mHelper.mRules=s.i&2?&rules:nullptr;
        v.mPoint164={s.Number(40),s.Number(41)};
        v.mUnknown16C=int(s.Value(34));
        v.mUnknown170=s.Number(43);
        v.mPoint174={s.Number(44),s.Number(45)};
        for (U i=0;i<4;++i) v.mValues17C[i]=s.Number(i+46);
        if (s.Signals()) {
            std::memcpy(&v.mPoint164.x,&Sample::signal,4);
            std::memcpy(&v.mValues17C[1],&Sample::signal,4);
        }
        v.mAbilities.resize(s.Count());
        for (U k=0;k<s.Count();++k) {
            auto& item=v.mAbilities[k];
            item.mBlueprint=k&1?&bp:nullptr;
            item.mActivationTick=int(s.Value(k));
            item.mRemainingUses=int(s.i+k);
            item.mName=s.name;
        }
        storage.reserve(2);
        storage.emplace_back(v);
        storage.emplace_back(v);
        storage.reserve(1);
        storage.reserve(3+s.i%5);
        Check(storage.size()==2 && storage.capacity()==3+s.i%5);
        auto& copy=storage[0];
        Check(!std::memcmp(&v.mEconomy,&copy.mEconomy,84));
        if (s.Signals()) Check(Bits(copy.mPoint164.x)==Sample::quiet && Bits(copy.mValues17C[1])==Sample::quiet);
        Check(v.mAbilities.begin()!=copy.mAbilities.begin());
        if (s.Count()) {
            copy.mAbilities[0].mRemainingUses=64;
            Check(v.mAbilities[0].mRemainingUses==int(s.i));
        }
        copy.mPersonality="independent allocation";
    }
    void Write(FILE* file,int version,bool first) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        w.PreRegisterOwned(REF_MakeDynamic<RRuleGameRules>(&rules));
        w.PreRegisterOwned(REF_MakeDynamic(&bp));
        w.Write(armyType,first?&src:&dst,nullptr);
        if (first) {
            w.Write(armyType,&dst,nullptr);
            w.Write(variableType,&storage[0],nullptr);
            variableType->mSerSave(&w,&storage[1],version,nullptr);
        } else w.Write(variableType,&restored,nullptr);
    }
    void Read(FILE* file,int version) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        r.PreRegister(REF_MakeDynamic<RRuleGameRules>(&rules));
        r.PreRegister(REF_MakeDynamic(&bp));
        r.Read(armyType,&dst,nullptr);
        IArmy blank;
        r.Read(armyType,&blank,nullptr);
        Check(blank.mVariable.mUnknown170==100.f && blank.mVariable.mValues17C[0]==1.f);
        Check(blank.mVariable.mUnknownB8 && blank.mVariable.mUnknown10F);
        r.Read(variableType,&blank.mVariable,nullptr);
        variableType->mSerLoad(&r,&restored,version,nullptr);
        Check(restored.mUnknown10D==(version<=1 || src.mVariable.mUnknown10D));
        Check(restored.mUnknown10E==(version<=2 || src.mVariable.mUnknown10E));
        Check(restored.mCategories[0].mHelper.mRules==(version>0?src.mVariable.mCategories[0].mHelper.mRules:nullptr));
        Check(restored.mCategories[0].mSet.Contains(511)==(version<=0));
    }
};
} // namespace armyvariable
int main(int argc,char** argv) {
    return armyvariable::Cases<armyvariable::Native>(argc>1?std::atoi(argv[1]):192,"armyvariable64.tmp");
}
