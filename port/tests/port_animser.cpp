#include "anim_native.h"
#include "animser_fixture.h"

namespace animtest {
struct Rules : Spec {
    RRawAnimBlueprint* raw=nullptr;
    RAnimPackBlueprint* pack=nullptr;
    int finds=0;
    std::string lookup;
    RRawAnimBlueprint* FindRawAnim(const RResId& id) override {
        ++finds;
        lookup=id.mName;
        return raw;
    }
    RAnimPackBlueprint* FindAnimPack(const RResId& id) override {
        ++finds;
        lookup=id.mName;
        return pack;
    }
};
struct Driver {
    Rules rules;
    std::vector<RRawAnimBlueprint*> raws;
    std::vector<RAnimPackBlueprint*> packs;

    void Helpers() {
        gpg::RTYPE_Register(&typeid(Rules),gpg::RTYPE_Of<RRuleGameRules>(),".?AVRRuleGameRules@Moho@@");
        for (auto* t:{gpg::RTYPE_Of<RRawAnimBlueprint>(),gpg::RTYPE_Of<RAnimPackBlueprint>(),
                     gpg::RTYPE_Of<RAnimEventsBlueprint>()})
            Check(t && t->mSerSaveConstructArgs && t->mSerLoadConstruct && t->mFuncs[2]);
    }
    void Save(FILE* file,int n) {
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        out.PreRegisterOwned(gpg::REF_MakeDynamic<RRuleGameRules>(&rules));
        auto write=[&](auto* p) { out.WritePointer(gpg::REF_MakeDynamic(p),gpg::kTrackUnowned,nullptr); };
        for (int i=0;i<n;++i) {
            auto* raw=new RRawAnimBlueprint(ArchiveName(i,false),&rules);
            auto* pack=new RAnimPackBlueprint(ArchiveName(i,true),&rules);
            raws.push_back(raw);
            packs.push_back(pack);
            raw->PostLoad();
            Check(raw->mEvents.mOwner==raw);
            if (i%2) write(raw);
            write(&raw->mEvents);
            write(pack);
            if (!(i%2)) write(raw);
            write(&raw->mEvents);
            write(raw);
        }
    }
    void Load(FILE* file,int n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        in.PreRegister(gpg::REF_MakeDynamic<RRuleGameRules>(&rules));
        auto read=[&](auto* p) {
            auto* info=in.ReadPointer(nullptr);
            Check(info->mObj==p && info->mType==gpg::REF_Make(p).mType && info->mState==gpg::kTrackOwned);
        };
        for (int i=0;i<n;++i) {
            rules.raw=raws[i];
            if (i%2) read(rules.raw);
            read(&rules.raw->mEvents);
            std::printf("%d %s",rules.finds,rules.lookup.c_str());
            rules.pack=i%3 ? packs[i] : nullptr;
            read(rules.pack);
            if (!(i%2)) read(rules.raw);
            read(&rules.raw->mEvents);
            std::printf(" %d %s\n",rules.finds,rules.lookup.c_str());
            read(rules.raw);
            Check(rules.finds==2*(i+1));
        }
    }
    void Drop() {
        for (auto* p:packs) gpg::REF_Make(p).Delete();
        for (auto* p:raws) gpg::REF_Make(p).Delete();
        gpg::REF_Make(new RAnimEventsBlueprint).Delete();
        Check(!RBlueprint::InstanceCount());
    }
};

static void MissingOwner(const char* path) {
    auto* raw=std::fopen(path,"w+b");
    Check(raw);
    {
        auto file=std::shared_ptr<FILE>(raw,&std::fclose);
        RAnimEventsBlueprint events;
        auto* type=gpg::RTYPE_Of<RAnimEventsBlueprint>();
        {
            gpg::BinaryWriteArchive out(file);
            gpg::SerSaveConstructResult result;
            type->mSerSaveConstructArgs(&out,&events,0,nullptr,&result);
            Check(result.mState==gpg::kTrackOwned && !result.mSaveFields);
        }
        std::rewind(raw);
        gpg::BinaryReadArchive in(file);
        gpg::SerConstructResult result;
        bool invalid=false;
        try { type->mSerLoadConstruct(&in,0,nullptr,&result); }
        catch (const std::runtime_error&) { invalid=true; }
        Check(invalid && !result.mObj);
    }
    std::remove(path);
}
} // namespace animtest
int main(int argc,char** argv) {
    Moho::ANIM_RegisterReflection();
    gpg::SER_RunHelpers();
    animtest::MissingOwner("animser64.tmp");
    return animtest::Archives<animtest::Driver>(argc>1 ? std::atoi(argv[1]) : 128,"animser64.tmp");
}
