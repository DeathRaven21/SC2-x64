#include "blueprint_types.h"
#include "sti_entity_support.h"
#include "shieldtypes_fixture.h"
#include "../src/moho/Shield.h"

namespace shieldtypes {
using namespace Moho;
using Vector=gpg::fastvector_n<PanelDef,1>;

struct Native : sti64::EntitySetup {
    gpg::RType* panel;
    gpg::RType* vector;
    const gpg::RIndexed* index;
    Native() {
        Shield::RegisterReflection();
        Shield::RegisterReflection();
        gpg::SER_RunHelpers();
        auto* type=bptest::Describe<Shield>();
        panel=bptest::Describe<PanelDef>();
        vector=bptest::Describe<gpg::fastvector<PanelDef>>();
        index=vector->IsIndexed();
        Sim sim;
        Shield proxy(sim);
        bptest::CheckObject(&proxy,type);
        using Copy=gpg::RRef*(*)(gpg::RRef*,gpg::RRef*);
        using Place=gpg::RRef*(*)(gpg::RRef*,void*);
        using PlaceCopy=gpg::RRef*(*)(gpg::RRef*,void*,gpg::RRef*);
        using Drop=void(*)(void*);
        auto ref=panel->NewRef();
        auto* p=static_cast<PanelDef*>(ref.mObj);
        Check(ref.mType==panel && p && !p->mMesh && !p->mOrnament && !p->mTick && !p->mActive);
        Set(*p,{3,1});
        gpg::RRef copied{},inplace{};
        reinterpret_cast<Copy>(panel->mFuncs[1])(&copied,&ref);
        Expect(*static_cast<PanelDef*>(copied.mObj),{3,1});
        alignas(PanelDef) unsigned char buffer[sizeof(PanelDef)];
        auto destroy=reinterpret_cast<Drop>(panel->mFuncs[5]);
        reinterpret_cast<Place>(panel->mFuncs[3])(&inplace,buffer);
        Check(inplace.mObj==buffer && inplace.mType==panel);
        destroy(buffer);
        reinterpret_cast<PlaceCopy>(panel->mFuncs[4])(&inplace,buffer,&copied);
        Check(inplace.mObj==buffer && inplace.mType==panel);
        Expect(*static_cast<PanelDef*>(inplace.mObj),{3,1});
        destroy(buffer);
        copied.Delete();ref.Delete();
    }

    void Set(PanelDef& p,const Sample& v) {
        std::memcpy(&p.mRotation,v.rotation,sizeof v.rotation);
        p.mMesh=v.mesh?&mesh:nullptr;
        p.mOrnament=v.ornament;p.mTick=v.tick;p.mActive=v.active;
    }
    void Expect(const PanelDef& p,const Sample& v) const {
        Check(!p.mMesh || p.mMesh==&mesh);
        v.Expect(&p.mRotation,p.mOrnament,p.mTick,p.mActive,p.mMesh!=nullptr);
    }
    PanelDef& At(Vector& v,U i) const {
        auto ref=index->SubscriptIndex(&v,int(i));
        Check(ref.mObj==&v[i] && ref.mType==panel);
        return v[i];
    }
    void Save(FILE* f,U count) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Vector v;
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            index->SetCount(&v,Count(i));
            for (U j=0;j<Count(i);++j) Set(At(v,j),{i,j});
            a.Write(vector,&v,nullptr);
            PanelDef single{};
            Set(single,{i,42});
            if (i%3==0) a.Write(panel,&single,nullptr);
            else panel->mSerSave(&a,&single,0,nullptr);
            gpg::RRef owner{};
            Check(&WriteMeshPointer(a,single.mMesh,&owner)==&a);
        }
    }
    void Load(FILE* f,U count) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Vector v;
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            a.Read(vector,&v,nullptr);
            Check(index->GetCount(&v)==int(Count(i)));
            bptest::Lexical(vector,&v);
            for (U j=0;j<Count(i);++j) Expect(At(v,j),{i,j});
            PanelDef single{};
            if (i%3==0) a.Read(panel,&single,nullptr);
            else panel->mSerLoad(&a,&single,0,nullptr);
            Expect(single,{i,42});
            RMeshBlueprint* value=&mesh;
            gpg::RRef owner{};
            Check(&ReadMeshPointer(a,value,&owner)==&a && value==single.mMesh);
        }
    }
};
} // namespace shieldtypes

int main(int argc,char** argv) {
    return anires::Run<shieldtypes::Native>(argc>1 ? std::atoi(argv[1]) : 512,"shieldtypes64.tmp");
}
