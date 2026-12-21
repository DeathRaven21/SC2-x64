#include "aniresource_native.h"
#include "sca_fixture.h"
#include "../src/moho/ScaResource.h"

namespace {
using namespace anires;

struct Driver {
    Files fs;
    ResourceManager manager{nullptr,Hooks()};
    CScaResourceFactory factory{&manager,Copy};
    gpg::RType* type;
    Driver() {
        input=&scatest::file;
        SCA_RegisterReflection();
        gpg::SER_RunHelpers();
        manager.Initialize();
        type=Metadata<RScaResource>();
        Check(factory.mType==type && factory.mPreloadType==type);
        CheckGroup(type,"anims");
    }
    ~Driver() { manager.Shutdown(); }
    static void Validate(const RScaResource* p) {
        Check(p && p->mName==Resolve(Name(".sca").c_str()) && p->Bytes().Size()==input->size());
    }
    void Save(FILE* f,U n) {
        std::vector<std::shared_ptr<RScaResource>> keep;
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(out,fs);
        Bindings(out,fs,f);
        for (sequence=0;sequence<n;++sequence) {
            scatest::Generate(sequence);
            auto name=Name(".sca"),physical=Resolve(name.c_str());
            auto loaded=GetScaResource(manager,name.c_str());
            auto stage=factory.PreloadResource(physical.c_str(),type);
            auto final=factory.FinalizeResource(physical.c_str(),type,stage,type);
            Check(lastRead==physical && loaded!=stage && stage==final && final.use_count()==2);
            Validate(loaded.get());
            Validate(static_cast<RScaResource*>(final.get()));
            stage.reset();
            Check(final.use_count()==1);
            auto ref=gpg::REF_Make(loaded.get());
            out.WritePointer(ref,gpg::kTrackShared,nullptr);
            out.WritePointer(ref,gpg::kTrackShared,nullptr);
            out.WritePointer({nullptr,type},gpg::kTrackShared,nullptr);
            keep.push_back(loaded);
        }
    }
    void Load(FILE* f,U n) {
        gpg::BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(in,manager);
        Bindings(in,manager);
        for (sequence=0;sequence<n;++sequence) {
            if (Missing()) scatest::file.clear();
            else scatest::Generate(sequence);
            auto* p=static_cast<RScaResource*>(ReadAlias(in,type));
            Check(bool(p)!=Missing());
            if (p) Validate(p);
        }
    }
};
} // namespace
int main(int argc,char** argv) {
    if (argc==3 && !std::strcmp(argv[1],"--archives")) {
        Moho::SCA_RegisterReflection();
        return anires::Mounted<Moho::RScaResource,Moho::CScaResourceFactory>(argv[2],"scafactory64.tmp");
    }
    return anires::Run<Driver>(argc>1 ? std::atoi(argv[1]) : 128,"scafactory64.tmp");
}
