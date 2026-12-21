#include "../src/moho/SkirmishTypes.h"
#include "../src/moho/GameRules.h"
#include "skirmishtypes_fixture.h"
#include <array>

namespace skirmishtypes {
using namespace Moho;
using namespace gpg;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

struct Native {
    Rules rules;
    RAiSkirmishCondition c;
    RAiSkirmishEventBlueprint e;
    RRef Root() { return {&rules,RTYPE_Of<RRuleGameRules>()}; }
    static void Setup() {
        SKIRMISH_RegisterTypes();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        bptest::Describe<RAiSkirmishCondition>();
        bptest::Describe<RSkirmishFactoryPlatoon>();
        auto* event=bptest::Describe<RAiSkirmishEventBlueprint>();
        bptest::Describe<RArchetypeResearchPlan>();
        bptest::Describe<RArchetypeEconomyItem>();
        bptest::Describe<RArchetypeNeuralPlatoonItem>();
        bptest::Constructors<RAiSkirmishCondition>();
        auto ref=event->NewRef();
        Check(ref.mObj && ref.mType==event);
        ref.Delete();
        for (auto* t:{event,RTYPE_Of<RAiSkirmishCondition>()}) {
            auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
            place(&ref,nullptr);
            Check(!ref.mObj && ref.mType==t);
            reinterpret_cast<void(*)(void*)>(t->mFuncs[2])(nullptr);
        }
        alignas(RAiSkirmishEventBlueprint) unsigned char storage[sizeof(RAiSkirmishEventBlueprint)];
        reinterpret_cast<RRef*(*)(RRef*,void*)>(event->mFuncs[3])(&ref,storage);
        Check(ref.mObj==storage && ref.mType==event);
        reinterpret_cast<void(*)(void*)>(event->mFuncs[5])(storage);
    }
    static void Finish() {}
    void Test(bptest::Environment& vm,U k) {
        auto visit=[&](auto& item) {
            auto ref=REF_Make(&item);
            std::printf("%d ",vm.Apply(ref));
            bptest::Print(vm.Snapshot(ref),false);
        };
        switch (k) {
        case 0: visit(c); break;
        case 1: { RSkirmishFactoryPlatoon p; visit(p); break; }
        case 2: visit(e); break;
        case 3: { RArchetypeResearchPlan p; Check(!p.mUnknown10); visit(p); break; }
        case 4: { RArchetypeEconomyItem p; visit(p); break; }
        case 5: { RArchetypeNeuralPlatoonItem p; visit(p); break; }
        }
    }
    void Seed(U i) {
        if (i&1) c.mConditionCategoryOne.mHelper.mRules=&rules;
        if (i&2) c.mConditionCategoryTwo.mHelper.mRules=&rules;
        for (U j=0;j<i%7;++j) {
            c.mConditionCategoryOne.mSet.Add(32*j+3);
            c.mConditionCategoryTwo.mSet.Add(300-47*j);
        }
    }
    static auto Fields(RAiSkirmishCondition& a,RAiSkirmishEventBlueprint& b) {
        return std::array<RRef,6>{REF_Make(&a.mConditionType),REF_Make(&a.mConditionCategoryTwo),
            REF_Make(&b.mEventType),REF_Make(&b.mRepeatType),REF_Make(&b.mThreatType),REF_Make(&b.mAlliance)};
    }
    void Save(FILE* file,int version) {
        BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        out.PreRegisterOwned(Root());
        for (auto ref:Fields(c,e))
            for (int j=0;j<2;++j) out.Write(ref.mType,ref.mObj,nullptr);
        auto* condition=RTYPE_Of<RAiSkirmishCondition>();
        auto* event=RTYPE_Of<RAiSkirmishEventBlueprint>();
        out.Write(condition,&c,nullptr);
        out.Write(event,&e,nullptr);
        out.Write(condition,&c,nullptr);
        out.Write(event,&e,nullptr);
        condition->mSerSave(&out,&c,version,nullptr);
        event->mSerSave(&out,&e,version,nullptr);
    }
    void Load(FILE* file,int version,bptest::Environment& vm) {
        BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        in.PreRegister(Root());
        RAiSkirmishCondition a;
        RAiSkirmishEventBlueprint b;
        for (auto ref:Fields(a,b))
            for (int j=0;j<2;++j) in.Read(ref.mType,ref.mObj,nullptr);
        auto* condition=RTYPE_Of<RAiSkirmishCondition>();
        auto* event=RTYPE_Of<RAiSkirmishEventBlueprint>();
        in.Read(condition,&a,nullptr);
        in.Read(event,&b,nullptr);
        in.Read(condition,&a,nullptr);
        in.Read(event,&b,nullptr);
        auto equal=[](const EntityCategory& x,const EntityCategory& y) {
            Check(x.mHelper.mRules==y.mHelper.mRules && x.mSet.Equals(y.mSet));
        };
        equal(a.mConditionCategoryOne,c.mConditionCategoryOne);
        equal(a.mConditionCategoryTwo,c.mConditionCategoryTwo);
        bptest::Print(vm.Snapshot(REF_Make(&a)),false);
        bptest::Print(vm.Snapshot(REF_Make(&b)),false);
        b.mResType="prior";
        condition->mSerLoad(&in,&a,version,nullptr);
        event->mSerLoad(&in,&b,version,nullptr);
        Check(b.mResType==(version>0 ? e.mResType:"prior"));
        bptest::Print(vm.Snapshot(REF_Make(&b)),false);
    }
};
} // namespace skirmishtypes

int main(int argc,char** argv) {
    return skirmishtypes::Run<skirmishtypes::Native>(argc,argv,"skirmishtypes64.tmp");
}
