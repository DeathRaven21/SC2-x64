#include "mathref_fixture.h"
#include "../src/moho/MathReflect.h"
#include "gpg/Archive.h"

namespace mathref {
using namespace Moho;
static gpg::RType* types[8];
struct Objects {
    AxisAlignedBox3f box;
    Vector2i xy;
    Vector3i xyz;
    Vector2f point;
    gpg::Vector3 vector;
    VEulers3 angles;
    VAxes3 axes;
    VMatrix4 matrix;
    void* Get(unsigned i) {
        void* objects[]{&box,&xy,&xyz,&point,&vector,&angles,&axes,&matrix};
        return objects[i];
    }
};
void Setup() {
    MATH_RegisterReflection();
    MATH_RegisterReflection();
    types[0]=gpg::RTYPE_Of<AxisAlignedBox3f>();
    types[1]=gpg::RTYPE_Of<Vector2i>();
    types[2]=gpg::RTYPE_Of<Vector3i>();
    types[3]=gpg::RTYPE_Of<Vector2f>();
    types[4]=gpg::RTYPE_Of<gpg::Vector3>();
    types[5]=gpg::RTYPE_Of<VEulers3>();
    types[6]=gpg::RTYPE_Of<VAxes3>();
    types[7]=gpg::RTYPE_Of<VMatrix4>();
    for (int phase=0;phase<2;++phase) {
        if (phase) gpg::SER_RunHelpers();
        for (auto* t:types) {
            std::printf("%s %d %d %d %d",t->GetName(),t->mSize,t->mVersion,t->mSerLoad!=nullptr,t->mSerSave!=nullptr);
            for (auto& field:t->mFields)
                std::printf(" %s.%s.%d",field.mName,field.mType->GetName(),field.mOffset);
            std::puts("");
        }
    }
    floats::Print(InvalidVector2f());
    floats::Print(InfiniteVector3f());
    floats::Print(ZeroQuaternionf());
    floats::Print(InvalidQuaternionf());
    floats::Print(InvalidMatrix4());
    std::puts("");
}
void Save(FILE* file,const Record& source,unsigned type,bool direct) {
    Objects values{};
    void* p=values.Get(type);
    auto* t=types[type];
    std::memcpy(p,&source,t->mSize);
    gpg::BinaryWriteArchive out(std::shared_ptr<FILE>(file,[](FILE*){}));
    if (direct) t->mSerSave(&out,p,0,nullptr);
    else out.Write(t,p,nullptr);
}
void Load(FILE* file,Record& target,unsigned type,bool direct) {
    Objects values{};
    void* p=values.Get(type);
    auto* t=types[type];
    gpg::BinaryReadArchive in(std::shared_ptr<FILE>(file,[](FILE*){}));
    if (direct) t->mSerLoad(&in,p,0,nullptr);
    else in.Read(t,p,nullptr);
    std::memcpy(&target,p,t->mSize);
}
void Finish() {}
} // namespace mathref
int main(int argc,char** argv) { return mathref::Run(argc,argv,"mathref64.tmp"); }
