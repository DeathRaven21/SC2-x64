#include "sti_entity_support.h"
#include "stientityinfo_fixture.h"
#include "gpg/RSharedPointerType.h"

namespace stiinfo {
using namespace Moho;
struct Native : sti64::EntitySetup {
    Native() {
        SSTIEntityConstantData c;
        Check(c.mEntity.value==0xf0000000u && !c.mBlueprint && !c.mUnknown08 && c.mUnknown0C);
    }
    void Save(FILE* f,U count) {
        auto resource=Animation();
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(a,files);
        Bind(a);
        for (U i=0;i<count;++i) {
            auto v=Generate(i);
            SSTIEntityConstantData c{{v.entity},v.blueprint ? &entity:nullptr,v.word,bool(v.flag)};
            SSTIEntityAttachInfo att{{v.attach}};
            SSTIEntityOrnamentInfo o{v.mesh ? &mesh:nullptr,{},v.index0,v.index1,v.f0,v.f1,v.b0,v.b1};
            std::memcpy(&o.mTransform,v.pose,sizeof v.pose);
            SSTIUVManipulatorInfo uv{{},v.index};
            std::memcpy(uv.mValues,v.uv,sizeof v.uv);
            SSTIUserThreadAnimationInfo anim{v.animation ? resource:nullptr,v.track0,v.track1,v.phase,v.enabled};
            EntityAttributes attr{};
            std::memcpy(attr.mWords,v.words,sizeof v.words);
            void* records[]{&c,&att,&o,&uv,&anim,&attr};
            for (U j=0;j<6;++j) {
                if (i%5==0 || (i%5==3 && j)) a.Write(types[j],records[j],nullptr);
                else types[j]->mSerSave(&a,records[j],0,nullptr);
            }
            gpg::RRef owner{};
            Check(&WriteEntityPointer(a,c.mBlueprint,&owner)==&a);
            Check(&WriteMeshPointer(a,o.mMesh,&owner)==&a);
            gpg::SER_WriteShared(a,anim.mAnimation,&owner);
            a.WriteUInt(v.word);
        }
    }
    void Load(FILE* f,U count) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(a,manager);
        Bind(a);
        std::weak_ptr<RScaResource> saved;
        for (U i=0;i<count;++i) {
            SSTIEntityConstantData c;
            SSTIEntityAttachInfo att{};
            SSTIEntityOrnamentInfo o{};
            SSTIUVManipulatorInfo uv{};
            SSTIUserThreadAnimationInfo anim{};
            EntityAttributes attr{};
            void* records[]{&c,&att,&o,&uv,&anim,&attr};
            for (U j=0;j<6;++j) {
                if (i%5==0 || (i%5==3 && j)) a.Read(types[j],records[j],nullptr);
                else types[j]->mSerLoad(&a,records[j],0,nullptr);
            }
            Check(!c.mBlueprint || c.mBlueprint==&entity);
            Check(!o.mMesh || o.mMesh==&mesh);
            gpg::RRef owner{};
            REntityBlueprint* bp=&entity;
            RMeshBlueprint* model=&mesh;
            Check(&ReadEntityPointer(a,bp,&owner)==&a && bp==c.mBlueprint);
            Check(&ReadMeshPointer(a,model,&owner)==&a && model==o.mMesh);
            std::shared_ptr<RScaResource> alias,copy;
            gpg::SER_ReadShared(a,alias,&owner);
            for (auto* p:{&alias,&alias,&copy}) copy=*p;
            Check(copy==anim.mAnimation && !copy.owner_before(anim.mAnimation)
                  && !anim.mAnimation.owner_before(copy));
            U word=1;
            a.ReadUInt(&word);
            Check(word==c.mUnknown08);
            Values v{};
            v.entity=c.mEntity.value;
            v.blueprint=bool(c.mBlueprint);
            v.word=c.mUnknown08;
            v.flag=c.mUnknown0C;
            v.attach=att.mEntity.value;
            v.mesh=bool(o.mMesh);
            std::memcpy(v.pose,&o.mTransform,sizeof v.pose);
            v.index0=o.mId;
            v.index1=o.mBone;
            v.f0=o.mScale;
            v.f1=o.mUnknown2C;
            v.b0=o.mUnknown30;
            v.b1=o.mUnknown31;
            std::memcpy(v.uv,uv.mValues,sizeof v.uv);
            v.index=uv.mUnknown18;
            v.animation=bool(anim.mAnimation);
            v.track0=anim.mId;
            v.track1=anim.mStartTick;
            v.phase=anim.mRate;
            v.enabled=anim.mLooping;
            if (anim.mAnimation) {
                if (!i) saved=anim.mAnimation;
                Check(saved.lock()==anim.mAnimation && !saved.owner_before(anim.mAnimation)
                      && !anim.mAnimation.owner_before(saved));
            }
            std::memcpy(v.words,attr.mWords,sizeof v.words);
            Validate(i,v);
        }
    }
};
} // namespace stiinfo

int main(int argc,char** argv) {
    return anires::Run<stiinfo::Native>(argc>1 ? std::atoi(argv[1]) : 256,"stientityinfo64.tmp");
}
