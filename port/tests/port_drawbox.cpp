#include "../src/moho/DrawBox.h"
#include "gpg/Archive.h"
#include "float_fixture.h"

using Box=Moho::draw::Box3f;
static gpg::RType* type;

static void Setup() {
    Moho::BOX_RegisterReflection();
    Moho::BOX_RegisterReflection();
    type=gpg::RTYPE_Of<Box>();
    gpg::SER_RunHelpers();
    std::printf("%s %d %d %d ",type->GetName(),type->mSize,
                type->mSerLoad!=nullptr,type->mSerSave!=nullptr);
    floats::Print(Moho::draw::InvalidBox());
    std::putchar('\n');
}

static void Geometry(const Box& a,const Box& b) {
    using namespace Moho::draw;
    using floats::Print;
    Print(LoadBox(a));
    Print(LoadBounds(a.center,a.axis[0]));
    Print(LoadSphere(a.center,a.extent.x));
    Print(LoadSegment(a.center,a.axis[0],a.extent.x));
    Print(gpg::Vector4{a.center.x,a.center.y,a.center.z,a.extent.x});
    auto v=b.center*a.extent.x;
    Print(v);
    v=v-b.axis[2];
    Print(v);
    v*=b.extent.y;
    Print(v);
    Print(Corners(a));
    Print(Enclose(a));
    Print(Enclose(a,b));
}

static void Save(FILE* file,Box& source,bool direct) {
    gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
    if (direct) type->mSerSave(&a,&source,0,nullptr);
    else a.Write(type,&source,nullptr);
}

static void Load(FILE* file,Box& target,bool direct) {
    gpg::BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
    if (direct) type->mSerLoad(&a,&target,0,nullptr);
    else a.Read(type,&target,nullptr);
}

#include "drawbox_script.inc"

int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 2048,"drawbox_port.tmp");
}
