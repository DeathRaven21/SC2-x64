#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/GameRules.h"
#include "abilityser_fixture.h"

namespace abilityser {
using namespace Moho;
static void Check(bool v) { if (!v) std::abort(); }
struct Spec : RRuleGameRules {
    int serial=0,finds=0;
    RAbilityBlueprint* reply=nullptr;
    std::string lookup;
    int NextBlueprintOrdinal() override { return ++serial; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RAbilityBlueprint* FindAbility(const RResId& name) override {
        ++finds;
        lookup=name.mName;
        return reply;
    }
    bool ResolveName(std::string&) override { std::abort(); }
};

struct Driver {
    gpg::RType* type=gpg::RTYPE_Of<RAbilityBlueprint>();
    Spec rules,other;
    std::vector<RAbilityBlueprint*> objects;
    gpg::RRef root{&rules,gpg::RTYPE_Of<RRuleGameRules>()};

    void Metadata() {
        gpg::RTYPE_Register(&typeid(Spec),root.mType,".?AVRRuleGameRules@Moho@@");
        Check(root.mType && root.mType->mSize==sizeof(RRuleGameRules));
        Check(type && type->mSerSaveConstructArgs && type->mSerLoadConstruct && type->mFuncs[2]);
        std::printf("%s %d\n",root.mType->GetName(),root.mType->mVersion);
    }
    void Save(FILE* file,int count) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        out.PreRegisterOwned(root);
        gpg::RRef owner{};
        WriteGameRules(out,&rules,&owner);
        WriteGameRules(out,nullptr,&owner);
        WriteGameRules(out,&rules,&owner);
        for (int i=0;i<count;++i) {
            auto* item=new RAbilityBlueprint("NOT_THIS_ID",&other);
            item->mRules=&rules;
            item->mResourceId.mName=Key(i);
            objects.push_back(item);
            for (int j=0;j<2;++j) out.WritePointer(gpg::REF_Make(item),gpg::kTrackUnowned,nullptr);
        }
    }
    void Load(FILE* file,int count) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        in.PreRegister(root);
        gpg::RRef owner{};
        Check(ReadGameRules(in,&owner)==&rules);
        Check(!ReadGameRules(in,&owner));
        Check(ReadGameRules(in,&owner)==&rules);
        for (int i=0;i<count;++i) {
            rules.reply=i%5 ? objects[i] : nullptr;
            auto* record=in.ReadPointer(nullptr);
            Check(record==in.ReadPointer(nullptr) && record->mObj==rules.reply && record->mType==type &&
                  record->mState==gpg::kTrackOwned && !record->mShared);
            Check(rules.finds==i+1);
            std::printf("%d %s %d\n",rules.finds,rules.lookup.c_str(),rules.reply!=nullptr);
        }
    }
    void Drop() {
        for (auto* item:objects) gpg::REF_Make(item).Delete();
        Check(!RBlueprint::InstanceCount());
    }
};

// Native guard for the original's invalid dereference after a null rules read.
static void MissingRules(const char* path) {
    auto* raw=std::fopen(path,"w+b");
    Check(raw);
    {
        auto file=std::shared_ptr<FILE>(raw,&std::fclose);
        Spec spec;
        RAbilityBlueprint item("ability",&spec);
        auto* type=item.GetClass();
        {
            gpg::BinaryWriteArchive out(file);
            gpg::SerSaveConstructResult result;
            type->mSerSaveConstructArgs(&out,&item,0,nullptr,&result);
            Check(result.mState==gpg::kTrackOwned && !result.mSaveFields);
        }
        std::rewind(raw);
        gpg::BinaryReadArchive in(file);
        gpg::SerConstructResult result;
        bool invalid=false;
        try { type->mSerLoadConstruct(&in,0,nullptr,&result); }
        catch (const std::runtime_error&) { invalid=true; }
        Check(invalid && !result.mObj && !spec.finds);
    }
    std::remove(path);
}
} // namespace abilityser
int main(int argc,char** argv) {
    Moho::ABILITY_RegisterReflection();
    gpg::SER_RunHelpers();
    abilityser::MissingRules("abilityser64.tmp");
    return abilityser::Run<abilityser::Driver>(argc>1 ? std::atoi(argv[1]) : 256,"abilityser64.tmp");
}
