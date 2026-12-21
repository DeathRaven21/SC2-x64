#include "sti_collections.h"
#include "gpg/RSharedPointerType.h"

namespace stivectors {
using Moho::STIAttachments;
using Moho::SSTIEntityAttachInfo;

// 0x609c10 exposes a single 4-byte slot. On spill, the saved inline limit
// needs an entire native pointer. Exercise a second spill after every reset.
static void CheckStorage() {
    struct Guarded { STIAttachments a; U tail=0x12345678; } g;
    static_assert(sizeof(g.a.mInline)>=sizeof(SSTIEntityAttachInfo*));
    for (U n:{1u,4u,31u,2u}) {
        auto& a=g.a;
        Check(a.empty() && a.capacity()==1 && a.mStart==a.mInline);
        a.resize(n,SSTIEntityAttachInfo{{n}});
        Check(a.size()==n && a.capacity()==n && (a.mStart==a.mInline)==(n==1));
        a.resize(n+2,SSTIEntityAttachInfo{{7}});
        STIAttachments copy(a),assigned;
        assigned=copy;
        a[0].mEntity.value=0;
        for (auto* p:{&assigned,&copy}) {
            Check(p->mStart!=a.mStart && p->mOriginal==p->mInline && p->size()==n+2);
            for (U k=0;k<n+2;++k) Check((*p)[k].mEntity.value==(k<n ? n:7));
            p->ResetStorage();
            Check(p->empty() && p->capacity()==1 && p->mStart==p->mInline);
            p->resize(3,SSTIEntityAttachInfo{});
            Check((*p)[2].mEntity.value==0xf0000000u);
        }
        a.ResetStorage();
        Check(g.tail==0x12345678);
    }
}

struct Native : sti64::CollectionSetup {
    Native() {
        sti64::Storage storage;
        auto& v=storage.views;
        Resize(v,1,0);
        Expect(v,0,Default());
        SSTIEntityAttachInfo ids[]{{{10}},{{11}}};
        Moho::SSTIUVManipulatorInfo uv[2]{{{},10},{{},11}};
        v.attach.GrowInsert(4,v.attach.begin(),ids,ids+2);
        v.uv.GrowInsert(4,v.uv.begin(),uv,uv+2);
        Check(v.attach[1].mEntity.value==11 && v.uv[0].mUnknown18==10);
        v.attach.EraseRange(v.attach.begin(),v.attach.begin()+1);
        v.uv.EraseRange(v.uv.begin(),v.uv.begin()+1);
        v.attach.reserve(7);
        v.uv.reserve(7);
        Check(v.attach.capacity()==7 && v.uv.capacity()==7);
        Check(v.attach[0].mEntity.value==11 && v.uv[0].mUnknown18==11);
        Check(v.attach[1].mEntity.value==0xf0000000u && v.uv[1].mUnknown18==~0u);
    }
    void Copy(sti64::Collections v,sti64::Collections dst,U i) {
        if (i%6==0) {
            dst.ornaments=Moho::STIOrnaments(v.ornaments);
            dst.animations=Moho::STIAnimations(v.animations);
        } else {
            dst.ornaments=v.ornaments;
            dst.animations=v.animations;
        }
        auto n=Count(i);
        Check(dst.ornaments.size()==n && dst.animations.size()==n && v.uv.size()==n && v.attach.size()==n);
        v.ornaments.swap(dst.ornaments);
        v.animations.swap(dst.animations);
        for (U k=0;k<n;++k) Expect(v,k,Sample(i,k));
        if (i%5==2) {
            dst.ornaments.clear();
            dst.animations.clear();
        }
    }
    void Save(FILE* f,U n) {
        auto resource=Animation();
        auto m=gpg::REF_MakeDynamic(&mesh);
        Check(m.mObj==&mesh && m.mType==gpg::RTYPE_Of<Moho::RMeshBlueprint>());
        auto r=gpg::REF_MakeDynamic(resource.get());
        Check(r.mObj==resource.get() && r.mType==gpg::RTYPE_Of<Moho::RScaResource>());
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Moho::ResourceArchiveContext context(a,files);
        Bind(a);
        sti64::Storage storage,dst;
        auto& v=storage.views;
        for (U i=0;i<n;++i) {
            if (i%3==1) v.Reset();
            Prepare(*this,v,resource,i);
            Copy(v,dst.views,i);
            for (U j=0;j<4;++j) {
                auto* t=vectors[j];
                if (i%4==1) t->mSerSave(&a,v.Address(j),1,nullptr);
                else a.Write(t,v.Address(j),nullptr);
            }
        }
        gpg::RRef owner{};
        gpg::SER_WriteShared(a,resource,&owner);
    }
    void Load(FILE* f,U n) {
        seen.reset();
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Moho::ResourceArchiveContext context(a,manager);
        Bind(a);
        sti64::Storage storage;
        auto& v=storage.views;
        for (U i=0;i<n;++i) {
            if (i%3==1) v.Reset();
            for (U j=0;j<4;++j) {
                auto* t=vectors[j];
                if (i%4==1) t->mSerLoad(&a,v.Address(j),1,nullptr);
                else a.Read(t,v.Address(j),nullptr);
            }
            Verify(v,i);
        }
        gpg::RRef owner{};
        std::shared_ptr<Moho::RScaResource> alias;
        gpg::SER_ReadShared(a,alias,&owner);
        Check(alias && (!n || (alias==seen.lock() && !seen.owner_before(alias) && !alias.owner_before(seen))));
    }
};
} // namespace stivectors

int main(int argc,char** argv) {
    stivectors::CheckStorage();
    return anires::Run<stivectors::Native>(argc>1 ? std::atoi(argv[1]) : 256,"sticollections64.tmp");
}
