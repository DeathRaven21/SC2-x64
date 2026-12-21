#include "sti_variable.h"

namespace stivar {
using namespace Moho;
using sti64::Variable;
using sti64::View;

struct Native : sti64::VariableSetup {
    Native() {
        std::vector<std::pair<EntId,Variable>> pairs;
        for (U i=0;i<4;++i) {
            pairs.emplace_back(EntId{i},Variable{});
            auto& v=pairs.back().second;
            v.mAttachments.resize(4,SSTIEntityAttachInfo{{7}});
            v.mUVManipulators.resize(4,SSTIUVManipulatorInfo{});
            v.mStrategicIcon=icon;
        }
        Check(icon.use_count()==5 && pairs.max_size()>4);
        pairs.clear();
        Check(icon.use_count()==1);
        Variable v;
        auto arrays=View(v);
        SSTIEntityAttachInfo ids[]{{{10}},{{11}}};
        SSTIUVManipulatorInfo uv[2]{{{},10},{{},11}};
        for (unsigned step=0;step<2;++step) {
            if (step) {
                arrays.attach.reserve(10);
                arrays.uv.reserve(10);
            }
            arrays.attach.InsertRange(arrays.attach.begin(),ids,ids+2);
            arrays.uv.InsertRange(arrays.uv.begin(),uv,uv+2);
            Check(arrays.attach[1].mEntity.value==11 && arrays.uv[0].mUnknown18==10);
        }
        U snan=0x7f812345;
        arrays.ornaments.resize(1);
        arrays.animations.resize(1);
        for (auto* p:{&v.mUnknown0C.x,&v.mUnknown1C[1],&v.mTransform28.rotation.w,
                      &v.mTransform44.position.y,&v.mUnknown60,&v.mUnknown64,
                      &v.mOrnaments[0].mScale,&v.mUserAnimations[0].mRate,&v.mUVManipulators[0].mValues[0]})
            std::memcpy(p,&snan,4);
        Variable copy(v),assigned;
        assigned=copy;
        for (auto* p:{&copy,&assigned}) {
            for (auto x:{p->mUnknown0C.x,p->mUnknown1C[1],p->mTransform28.rotation.w,p->mTransform44.position.y,
                         p->mUnknown60,p->mUnknown64,p->mOrnaments[0].mScale,p->mUserAnimations[0].mRate})
                Check(floats::Bits(x)==0x7fc12345);
            Check(floats::Bits(p->mUVManipulators[0].mValues[0])==snan);
        }
        Check(assigned.mAttachments[2].mEntity.value==10 && assigned.mUVManipulators[3].mUnknown18==11);
    }
    void Save(FILE* f,U n) {
        anires::input=&scatest::file;
        auto animation=Animation();
        anires::input=&scmtest::file;
        auto model=GetScmResource(manager,anires::Name(".scm").c_str());
        Check(bool(model));
        auto strings=std::make_shared<STIStringMap>(stistr::Expected(13));
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(a,files);
        Bind(a);
        gpg::RRef owner{};
        gpg::SER_WriteShared(a,animation,&owner);
        Variable assigned;
        for (U i=0;i<n;++i) {
            Variable v;
            auto arrays=View(v);
            stivectors::Prepare(*this,arrays,animation,i);
            Fill(v,Sample(i),model,strings);
            Variable copy(v);
            assigned=copy;
            ExpectVariable(copy,i);
            ExpectVariable(assigned,i);
            Check(assigned.mScmResource==v.mScmResource && assigned.mStrings==v.mStrings);
            Check(assigned.mAttachments.begin()!=v.mAttachments.begin() && assigned.mUVManipulators.begin()!=v.mUVManipulators.begin());
            if (i%5) type->mSerSave(&a,&assigned,2,nullptr);
            else a.Write(type,&assigned,nullptr);
            a.Write(gpg::RTYPE_Of<EVisibilityMode>(),&assigned.mVisibility,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        seen.reset();
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        ResourceArchiveContext context(a,manager);
        Bind(a);
        gpg::RRef owner{};
        anires::input=&scatest::file;
        std::shared_ptr<RScaResource> animation;
        gpg::SER_ReadShared(a,animation,&owner);
        Check(bool(animation));
        seen=animation;
        anires::input=&scmtest::file;
        std::shared_ptr<RScmResource> model;
        STISharedStrings strings;
        Variable v;
        v.mStrategicIcon=icon;
        for (U i=0;i<n;++i) {
            if (i%5) type->mSerLoad(&a,&v,2,nullptr);
            else a.Read(type,&v,nullptr);
            EVisibilityMode mode{};
            a.Read(gpg::RTYPE_Of<EVisibilityMode>(),&mode,nullptr);
            Check(mode==v.mVisibility);
            if (!i) {
                model=v.mScmResource;
                strings=v.mStrings;
            }
            Check(!v.mScmResource || (model==v.mScmResource && !model.owner_before(v.mScmResource) && !v.mScmResource.owner_before(model)));
            Check(!v.mStrings || (strings==v.mStrings && !strings.owner_before(v.mStrings) && !v.mStrings.owner_before(strings)));
            ExpectVariable(v,i);
        }
    }
};
} // namespace stivar

int main(int argc,char** argv) {
    return anires::Run<stivar::Native>(argc>1 ? std::atoi(argv[1]) : 256,"stivariable64.tmp");
}
