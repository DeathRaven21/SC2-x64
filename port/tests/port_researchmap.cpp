#include "researchmap_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArmyResearch.h"
#include "../src/moho/ArmyResearchArchive.h"
#include "../src/moho/GameRules.h"
#include <windows.h>

namespace researchmap {
using namespace Moho;
using namespace gpg;
using Mods=std::map<U,EntityCategory>;
static RType *defType,*modsType,*defsType,*syncType;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Rules rules;
    ResearchDefinitions defs;
    ResearchChanges sync;
    ResearchDef sample;
    static void Setup() {
        RESEARCH_RegisterArmyArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Rules),RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        defType=bptest::Describe<ResearchDef>();
        modsType=bptest::Describe<Mods>();
        defsType=bptest::Describe<ResearchDefinitions>();
        syncType=bptest::Describe<ResearchChanges>();
        Verify(modsType==RTYPE_Of<Mods>() && defsType==RTYPE_Of<ResearchDefinitions>());
        Verify(syncType==RTYPE_Of<ResearchChanges>());
    }
    static void Finish() {}
    void Fill(ResearchDef& def,const Input& s,U seed) {
        def.mLevel=seed;
        def.mFlags=~seed;
        def.mName=s.Name(seed);
        s.Modifiers(seed,[&](U key,U value) {
            EntityCategory c;
            if (value&1) c.mHelper.mRules=&rules;
            s.Members(value,[&](U n) { Verify(c.mSet.Add(n).mInserted); });
            Verify(def.mModifiers.emplace(key,c).second);
        });
    }
    void Add(const Input& s,U i) {
        U seed=s.Seed(i);
        ResearchDef def;
        Fill(def,s,seed);
        Show(defs.emplace(s.Key(i),def).second);
        Show(sync.emplace(s.Key(i),SResearchSyncInfo{seed,~seed}).second);
    }
    void Describe(ResearchDef& def) {
        Show(def.mLevel);Show(def.mFlags);Show(U(def.mName.size()));
        for (unsigned char c:def.mName) std::printf("%02x",unsigned(c));
        bptest::Lexical(modsType,&def.mModifiers);
        for (auto& [key,c]:def.mModifiers) {
            Show(key);
            Verify(!c.mHelper.mRules || c.mHelper.mRules==&rules);
            Show(!!c.mHelper.mRules);Show(c.mSet.mFirstWord);
            for (U word:c.mSet.mWords) Show(word);
        }
    }
    void Copies(ResearchDef& def) {
        using Copy=RRef*(*)(RRef*,RRef*);
        using Place=RRef*(*)(RRef*,void*,RRef*);
        using Destroy=void(*)(void*);
        RRef ref=REF_Make(&def),copy{};
        auto check=[&] {
            Verify(copy.mObj && copy.mObj!=&def && copy.mType==defType);
            auto& d=*static_cast<ResearchDef*>(copy.mObj);
            if (!d.mModifiers.empty()) Verify(&*d.mModifiers.begin()!=&*def.mModifiers.begin());
            Describe(d);
        };
        reinterpret_cast<Copy>(defType->mFuncs[1])(&copy,&ref);
        check();
        copy.Delete();
        alignas(ResearchDef) unsigned char storage[sizeof(ResearchDef)];
        reinterpret_cast<Place>(defType->mFuncs[4])(&copy,storage,&ref);
        check();
        reinterpret_cast<Destroy>(defType->mFuncs[5])(storage);
        copy=defType->NewRef();
        auto* blank=static_cast<ResearchDef*>(copy.mObj);
        Verify(blank && copy.mType==defType && !blank->mLevel && blank->mModifiers.empty());
        copy.Delete();
        reinterpret_cast<RRef*(*)(RRef*,void*)>(defType->mFuncs[3])(&copy,storage);
        Verify(copy.mObj==storage && copy.mType==defType);
        reinterpret_cast<Destroy>(defType->mFuncs[5])(storage);
    }
    void Populate(const Input& s) {
        for (U i=0;i<s.Size();++i) Add(s,i);
        Fill(sample,s,s.Seed(27));
        Copies(sample);
    }
    void Write(FILE* file,const Input& s) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_MakeDynamic<RRuleGameRules>(&rules));
        RRef owner{};
        if (s.index&1) {
            a.Write(defsType,&defs,nullptr);
            a.Write(syncType,&sync,nullptr);
        } else {
            defsType->mSerSave(&a,&defs,0,&owner);
            syncType->mSerSave(&a,&sync,0,&owner);
        }
        if (s.Mode()==0 || s.Mode()>4) a.Write(defType,&sample,&owner);
        else defType->mSerSave(&a,&sample,0,&owner);
        a.Write(modsType,&sample.mModifiers,&owner);
        SResearchSyncInfo value{s.Seed(50),s.Seed(51)};
        for (int i=0;i<2;++i) a.Write(RTYPE_Of<SResearchSyncInfo>(),&value,&owner);
    }
    void Read(FILE* file,const Input& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_MakeDynamic<RRuleGameRules>(&rules));
        RRef owner{};
        Add(s,30);
        if (s.index&1) {
            a.Read(defsType,&defs,nullptr);
            a.Read(syncType,&sync,nullptr);
        } else {
            defsType->mSerLoad(&a,&defs,0,&owner);
            syncType->mSerLoad(&a,&sync,0,&owner);
        }
        bptest::Lexical(defsType,&defs);
        bptest::Lexical(syncType,&sync);
        for (auto& [key,d]:defs) { Show(key);Describe(d); }
        for (auto& [key,v]:sync) { Show(key);Show(v.mWord0);Show(v.mWord4); }
        ResearchDef restored;
        Fill(restored,s,s.Seed(26));
        if (s.Mode()==0 || s.Mode()>4) a.Read(defType,&restored,&owner);
        else defType->mSerLoad(&a,&restored,0,&owner);
        Describe(restored);
        a.Read(modsType,&restored.mModifiers,&owner);
        Describe(restored);
        for (int i=0;i<2;++i) {
            SResearchSyncInfo value;
            a.Read(RTYPE_Of<SResearchSyncInfo>(),&value,&owner);
            Verify(value.mWord0==s.Seed(50) && value.mWord4==s.Seed(51));
        }
    }
};
} // namespace researchmap

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return researchmap::Cases<researchmap::Native>(
        argc>1 ? std::atoi(argv[1]):256,"researchmap64.tmp");
}
