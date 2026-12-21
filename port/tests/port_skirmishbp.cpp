#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/LuaTable.h"
#include "skirmishbp_fixture.h"
#include <array>

namespace skirmishbp {
using namespace Moho;
struct Rules final : RRuleGameRules {
    gpg::TimedMutex mutex;
    int serial=0;
    int NextBlueprintOrdinal() override { return ++serial; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory ParseCategory(const char* expr) override {
        unsigned i=Parse(expr);
        EntityCategory c;
        c.mHelper.mRules=this;
        c.mSet.Add(i);
        c.mSet.Add(i+150);
        return c;
    }
    gpg::TimedMutex& GetMutex() override { ++locks; return mutex; }
};
void Setup(bool binary) {
    SKIRMISH_RegisterReflection();
    SKIRMISH_RegisterReflection();
    gpg::SER_RunHelpers();
    if (binary) return;
    bptest::Describe<RAiSkirmishItemBlueprint>();
    bptest::Describe<RAiSkirmishEngineerBlueprint>();
    bptest::Describe<RAiSkirmishFactoryBlueprint>();
    bptest::Describe<RAiSkirmishFormBlueprint>();
    bptest::Describe<RAiSkirmishResponseBlueprint>();
    bptest::Describe<RAiSkirmishBaseBlueprint>();
    bptest::Describe<RAiSkirmishArchetypeBlueprint>();
}
template<class T> std::string Load(Environment& env,Environment& dest) {
    Rules rules;
    T data("initial",&rules);
    bptest::CheckObject(&data,gpg::RTYPE_Of<T>());
    auto ref=gpg::REF_MakeDynamic(&data);
    LuaObject input(env.L,-1);
    auto result=bpdata::U32(env.Apply(ref));
    data.PostLoad();
    trace.clear();
    if constexpr (std::is_base_of_v<RAiSkirmishItemBlueprint,T>) {
        RAiSkirmishItemBlueprint* p=&data;
        Check(p->AsItem()==p);
        Check((p->AsEngineer()!=nullptr)==std::is_same_v<T,RAiSkirmishEngineerBlueprint>);
        Check((p->AsFactory()!=nullptr)==std::is_same_v<T,RAiSkirmishFactoryBlueprint>);
        Check((p->AsForm()!=nullptr)==std::is_same_v<T,RAiSkirmishFormBlueprint>);
        data.ParseConditions(rules);
        for (auto& group:data.mConditions) for (auto& c:group)
            for (auto* set:{&c.mConditionCategoryOne,&c.mConditionCategoryTwo})
                Category(set->mHelper.mRules==&rules,U(set->mSet.Count()));
    }
    if constexpr (std::is_same_v<T,RAiSkirmishResponseBlueprint>) {
        data.LoadResponseData(input);
        auto target=LuaNil(dest.L);
        locks=0;
        data.CopyResponseData(target);
        Check(locks==1 && rules.mutex.TryLockUntil(0));
        rules.mutex.unlock();
        if (target.Push()) {
            trace+=bpdata::Export(dest.L,-1);
            lua_pop(dest.L,1);
        }
    }
    return result+env.Snapshot(ref)+trace;
}
std::string Apply(Environment& source,Environment& dest,U kind) {
    switch (kind) {
    case 0: return Load<RAiSkirmishItemBlueprint>(source,dest);
    case 1: return Load<RAiSkirmishEngineerBlueprint>(source,dest);
    case 2: return Load<RAiSkirmishFactoryBlueprint>(source,dest);
    case 3: return Load<RAiSkirmishFormBlueprint>(source,dest);
    case 4: return Load<RAiSkirmishResponseBlueprint>(source,dest);
    case 5: return Load<RAiSkirmishBaseBlueprint>(source,dest);
    case 6: return Load<RAiSkirmishArchetypeBlueprint>(source,dest);
    default: std::abort();
    }
}
template<class T> void Catalog(int n) {
    catalogtest::Driver<T> driver;
    catalogtest::Run(driver,n,false,"skirmishbp64.tmp");
}
static void ItemFields(int n) {
    using namespace gpg;
    Environment env;
    Rules rules;
    auto* type=RTYPE_Of<RAiSkirmishItemBlueprint>();
    RRef root{&rules,RTYPE_Of<RRuleGameRules>()};
    RTYPE_Register(&typeid(Rules),root.mType,".?AVRRuleGameRules@Moho@@");
    auto fields=[](RAiSkirmishItemBlueprint& obj) {
        return std::array<RRef,3>{REF_Make(&obj.mSkirmishResourceType),REF_Make(&obj.mItemGroups),
                                  REF_Make(&obj.mConditions)};
    };
    auto* f=std::fopen("skirmishbp64.tmp","w+b");
    Check(f);
    {
        BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        out.PreRegisterOwned(root);
        for (int i=0;i<n;++i) {
            RAiSkirmishItemBlueprint obj("initial",&rules);
            env.Synthetic(Input(i,0));
            Check(env.Apply(REF_Make(&obj)));
            trace.clear();
            obj.ParseConditions(rules);
            for (auto field:fields(obj))
                for (int j=0;j<2;++j) out.Write(field.mType,field.mObj,nullptr);
            out.Write(type,&obj,nullptr);
        }
    }
    DumpArchive(f);
    {
        BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        in.PreRegister(root);
        RAiSkirmishItemBlueprint obj("initial",&rules);
        for (int i=0;i<n;++i) {
            for (auto field:fields(obj))
                for (int j=0;j<2;++j) in.Read(field.mType,field.mObj,nullptr);
            in.Read(type,&obj,nullptr);
            Check(obj.mBlueprintId=="initial");
            for (auto& group:obj.mConditions) for (auto& c:group) {
                Check((c.mConditionCategoryOne.mHelper.mRules==&rules)==!c.mConditionCategoryStringOne.empty());
                Check((c.mConditionCategoryTwo.mHelper.mRules==&rules)==!c.mConditionCategoryStringTwo.empty());
            }
            bptest::Print(env.Snapshot(REF_Make(&obj)),false);
        }
    }
    Check(std::fgetc(f)==EOF);
    std::fclose(f);
    std::remove("skirmishbp64.tmp");
}
void Archive(int n) {
    ItemFields(n);
    Catalog<RAiSkirmishItemBlueprint>(n);
    Catalog<RAiSkirmishEngineerBlueprint>(n);
    Catalog<RAiSkirmishFactoryBlueprint>(n);
    Catalog<RAiSkirmishFormBlueprint>(n);
    Catalog<RAiSkirmishResponseBlueprint>(n);
    Catalog<RAiSkirmishBaseBlueprint>(n);
    Catalog<RAiSkirmishArchetypeBlueprint>(n);
}
void Finish() {}
} // namespace skirmishbp

int main(int argc,char** argv) { return skirmishbp::Run(argc,argv); }
