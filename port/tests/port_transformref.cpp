#include "transformref_fixture.h"
#include "../src/moho/TransformReflect.h"
#include "gpg/Archive.h"

namespace transforms {
using namespace Moho;
static gpg::RType* types[3];
void Setup() {
    TRANSFORM_RegisterReflection();
    TRANSFORM_RegisterReflection();
    types[0]=gpg::RTYPE_Of<Vector4f>();
    types[1]=gpg::RTYPE_Of<Quaternionf>();
    types[2]=gpg::RTYPE_Of<VTransform>();
    for (int phase=0;phase<2;++phase) {
        if (phase) gpg::SER_RunHelpers();
        for (auto* t:types) {
            std::printf("%s %d %d %d %d",t->GetName(),t->mSize,t->mVersion,t->mSerLoad!=nullptr,t->mSerSave!=nullptr);
            for (const auto& f:t->mFields)
                std::printf(" %s.%s.%d",f.mName,f.mType->GetName(),f.mOffset);
            std::puts("");
        }
    }
    floats::Print(ZeroVector4f());
    floats::Print(InvalidVector4f());
}
struct Record {
    Vector4f v{};
    VTransform pose{};
    void* Object(unsigned type) {
        if (!type) return &v;
        if (type==1) return &pose.rotation;
        return &pose;
    }
};
void Save(FILE* f,const Values& source,unsigned type,unsigned mode) {
    Record rec;
    auto* p=rec.Object(type);
    auto* t=types[type];
    std::memcpy(p,&source,t->mSize);
    gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
    if (mode==1) t->mSerSave(&a,p,0,nullptr);
    else a.Write(t,p,nullptr);
}
void Load(FILE* f,Values& target,unsigned type,unsigned mode) {
    Record rec;
    auto* p=rec.Object(type);
    auto* t=types[type];
    gpg::BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
    if (mode==1) t->mSerLoad(&a,p,0,nullptr);
    else a.Read(t,p,nullptr);
    std::memcpy(&target,p,t->mSize);
}
void Finish() {}
} // namespace transforms

int main(int argc,char** argv) { return transforms::Run(argc,argv,"transformref64.tmp"); }
