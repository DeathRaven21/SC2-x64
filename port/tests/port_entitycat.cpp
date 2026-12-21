#include "entitycat_fixture.h"
#include "../src/moho/EntityCategory.h"
#include "../src/moho/GameRules.h"

namespace entitycat {
using namespace Moho;
using namespace gpg;
static RType *type,*helper;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Rules rules;
    EntityCategory v[2];
    RRef Root() { return {&rules,RTYPE_Of<RRuleGameRules>()}; }
    static void Setup() {
        ENTITYCATEGORY_RegisterReflection();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        type=RTYPE_Of<EntityCategory>();
        helper=RTYPE_Of<EntityCategoryHelper>();
        Check(type->mSize==sizeof(EntityCategory) && helper->mSize==sizeof(EntityCategoryHelper));
        for (auto* t:{helper,type}) {
            Check(t->mSerSave && t->mSerLoad);
            std::printf("%s/%u ",t->GetName(),t->mVersion);
        }
        std::putchar('\n');
        for (auto* f:type->mFuncs) Check(f);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[2])(nullptr);
    }
    Native(U i) {
        for (U j=0;j<2;++j) v[j].mHelper.mRules=i&(1u<<j) ? &rules:nullptr;
    }
    void Add(U j,U ordinal) {
        struct TestBlueprint : RBlueprint {
            using RBlueprint::RBlueprint;
            RType* GetClass() const override { std::abort(); }
            RRef GetDerivedObjectRef() override { std::abort(); }
        } bp("",&rules);
        bp.mBlueprintOrdinal=int(ordinal);
        auto result=v[j].Add(bp);
        Check(result.mIt.mOrdinal.mSet==&v[j].mSet && result.mIt.mOrdinal.mPos==ordinal);
        Check(result.mIt.mHelper.mRules==v[j].mHelper.mRules);
        std::putchar(result.mInserted ? '+':'-');
    }
    void Show(EntityCategory& c) {
        auto first=c.begin(),last=c.end();
        Check(!c.mHelper.mRules || c.mHelper.mRules==&rules);
        Check(first.mHelper.mRules==c.mHelper.mRules && last.mHelper.mRules==c.mHelper.mRules);
        Check(first.mOrdinal.mSet==&c.mSet && last.mOrdinal.mSet==&c.mSet);
        Trace(c.mHelper.mRules,c.empty(),first.mOrdinal.mPos,last.mOrdinal.mPos,
              c.mSet.mFirstWord,c.mSet.mWords.begin(),c.mSet.mWords.end());
    }
    void Operations() {
        Show(v[0]); Show(v[1]);
        auto sum=v[0]+v[1],diff=v[0]-v[1],common=v[0]*v[1];
        Show(sum); Show(diff); Show(common);
        EntityCategory t(v[0]);
        Show(t-=v[1]);
        t=v[0];
        Show(t*=v[1]);
        t.mSet.mFirstWord=v[1].mSet.mFirstWord;
        t.mSet.mWords=v[1].mSet.mWords;
        Show(t);
    }
    void Copies() {
        for (auto& source:v) {
            alignas(EntityCategory) unsigned char place[sizeof(EntityCategory)];
            auto* copy=new(place) EntityCategory(source);
            Check(copy->mSet.mWords.begin()!=source.mSet.mWords.begin());
            Check(copy->mHelper.mRules==source.mHelper.mRules);
            Show(*copy);
            copy->~EntityCategory();
            Show(source);
        }
        auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(type->mFuncs[1]);
        auto construct=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
        auto constructCopy=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(type->mFuncs[4]);
        auto destroy=reinterpret_cast<void(*)(void*)>(type->mFuncs[5]);
        RRef ref=REF_MakeDynamic(v);
        Check(ref.mObj==v && ref.mType==type);
        for (int j=0;j<4;++j) {
            alignas(EntityCategory) unsigned char place[sizeof(EntityCategory)];
            RRef out;
            switch (j) {
            case 0: out=type->NewRef(); break;
            case 1: Check(copy(&out,&ref)==&out); break;
            case 2: Check(construct(&out,place)==&out); break;
            case 3: Check(constructCopy(&out,place,&ref)==&out); break;
            }
            Check(out.mObj && out.mType==type && (j<2 || out.mObj==place));
            Show(*static_cast<EntityCategory*>(out.mObj));
            if (j<2) out.Delete();
            else destroy(out.mObj);
        }
        RRef out;
        construct(&out,nullptr);
        Check(!out.mObj && out.mType==type);
        constructCopy(&out,nullptr,&ref);
        Check(!out.mObj && out.mType==type);
    }
    void Save(FILE* file) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(Root());
        WriteGameRules(a,v[0].mHelper.mRules,nullptr);
        for (auto& c:v) a.Write(helper,&c.mHelper,nullptr);
        for (auto& c:v) a.Write(type,&c,nullptr);
    }
    void Load(FILE* file) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(Root());
        Check(ReadGameRules(a,nullptr)==v[0].mHelper.mRules);
        EntityCategoryHelper h;
        for (auto& c:v) {
            a.Read(helper,&h,nullptr);
            Check(h.mRules==c.mHelper.mRules);
        }
        EntityCategory t;
        for (int j=0;j<2;++j) {
            a.Read(type,&t,nullptr);
            Show(t);
        }
    }
};
} // namespace entitycat

int main(int argc,char** argv) {
    return entitycat::Run<entitycat::Native>(argc,argv,"entitycat64.tmp");
}
