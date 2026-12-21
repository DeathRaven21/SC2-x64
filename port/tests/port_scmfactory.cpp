#include "aniresource_native.h"
#include "scm_fixture.h"
#include "../src/moho/ScmFactory.h"
#include "gpg/RSharedPointerType.h"

namespace {
using namespace anires;
struct Driver {
    Files fs;
    ResourceManager manager{nullptr,Hooks()};
    CScmResourceFactory factory{&manager,Copy};
    gpg::RType* base;
    Driver() {
        input=&scmtest::file;
        SCM_RegisterReflection();
        gpg::SER_RunHelpers();
        manager.Initialize();
        base=gpg::RTYPE_Of<CAniSkel>();
        Check(base && base->mSize==sizeof(CAniSkel) && !base->mSerSaveConstructArgs && !base->mSerLoadConstruct);
        std::printf("%s %d\n",base->GetName(),base->mVersion);
        auto* root=Metadata<CAniDefaultSkel>();
        auto* resource=Metadata<CAniResourceSkel>();
        auto* mesh=Metadata<RScmResource>();
        for (auto* t:{root,resource})
            Check(t->mBases.size()==1 && t->mBases.front().mType==base && !t->mBases.front().mOffset);
        Check(factory.mType==mesh && factory.mPreloadType==mesh);
        CheckGroup(mesh,"models");
    }
    ~Driver() { manager.Shutdown(); }
    static bool Skeleton() { return sequence%2 && !Missing(); }
    template<class T>
    static void Write(gpg::WriteArchive& out,const std::shared_ptr<T>& p) {
        gpg::SER_WriteShared(out,p);
        gpg::SER_WriteShared(out,p);
        gpg::SER_WriteShared(out,std::shared_ptr<T>{});
    }
    void Save(FILE* f,U n) {
        std::vector<std::shared_ptr<RScmResource>> keep;
        gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(out,fs);
        Bindings(out,fs,f);
        Write(out,DefaultSkel());
        for (sequence=0;sequence<n;++sequence) {
            scmtest::Generate(sequence);
            auto name=Name(".scm"),path=Resolve(name.c_str());
            auto loaded=GetScmResource(manager,name.c_str());
            Check(loaded && loaded.use_count()==1 && lastRead==path);
            auto stage=factory.PreloadResource(path.c_str(),factory.mPreloadType);
            auto final=factory.FinalizeResource(path.c_str(),factory.mType,stage,factory.mPreloadType);
            Check(stage && stage!=loaded && stage==final && stage.use_count()==2);
            if (Skeleton()) Write<CAniSkel>(out,loaded->Skeleton());
            else Write(out,loaded);
            keep.push_back(loaded);
        }
    }
    void Load(FILE* f,U n) {
        auto handle=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f);
        {
            gpg::BinaryReadArchive in(handle);
            ResourceArchiveContext context(in,manager);
            Bindings(in,manager);
            Check(ReadAlias(in,base)==DefaultSkel().get());
            for (sequence=0;sequence<n;++sequence) {
                if (Missing()) scmtest::file.clear();
                else scmtest::Generate(sequence);
                auto name=Resolve(Name(".scm").c_str());
                if (Skeleton()) {
                    auto* p=static_cast<CAniSkel*>(ReadAlias(in,base));
                    auto* resource=dynamic_cast<CAniResourceSkel*>(p);
                    Check(resource && resource->mName==name);
                } else {
                    std::shared_ptr<RScmResource> first,second;
                    gpg::SER_ReadShared(in,first);
                    gpg::SER_ReadShared(in,second);
                    Check(bool(first)!=Missing() && first==second);
                    if (first) {
                        Check(first.use_count()==3 && first->mName==name);
                        auto ref=gpg::REF_Make(first.get());
                        Check(gpg::REF_UpcastStatic(ref,factory.mType).mObj==first.get());
                    }
                    gpg::SER_ReadShared(in,second);
                    Check(!second);
                }
            }
        }
        // Legacy unowned records are adopted once, even through aliases.
        std::rewind(f);
        {
            auto* root=gpg::RTYPE_Of<CAniDefaultSkel>();
            auto previous=root->mSerLoadConstruct;
            root->mSerLoadConstruct=[](gpg::ReadArchive*,int,gpg::RRef*,gpg::SerConstructResult* r) {
                r->SetUnowned(gpg::REF_Make(new CAniDefaultSkel),1);
            };
            std::shared_ptr<CAniDefaultSkel> a,b;
            {
                gpg::BinaryReadArchive in(handle);
                gpg::SER_ReadShared(in,a);
                gpg::SER_ReadShared(in,b);
                Check(a && b==a && a.use_count()==3);
                gpg::SER_ReadShared(in,b);
                Check(!b && a.use_count()==2);
            }
            Check(a.use_count()==1 && a->FindBone("Root")==0);
            root->mSerLoadConstruct=previous;
        }
        // A missing parent in the original skeleton helper dereferences
        // address 0x2c. Exercise only the guarded native behavior.
        std::rewind(f);
        ResourceManager empty(nullptr,Hooks());
        gpg::BinaryReadArchive in(handle);
        ResourceArchiveContext context(in,empty);
        Check(ReadAlias(in,base)==DefaultSkel().get());
        for (sequence=0;sequence<n;++sequence) Check(!ReadAlias(in,Skeleton() ? base : factory.mType));
    }
};
} // namespace
int main(int argc,char** argv) {
    if (argc==3 && !std::strcmp(argv[1],"--archives")) {
        Moho::SCM_RegisterReflection();
        return anires::Mounted<Moho::RScmResource,Moho::CScmResourceFactory>(argv[2],"scmfactory64.tmp");
    }
    return anires::Run<Driver>(argc>1 ? std::atoi(argv[1]) : 128,"scmfactory64.tmp");
}
