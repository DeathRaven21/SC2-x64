#include "../src/moho/BoundsReflect.h"
#include "gpg/Archive.h"
#include "float_fixture.h"

static gpg::RType* types[2];
static void Info(gpg::RType* t) {
    std::printf("%s %d %d %d %d",t->GetName(),t->mSize,t->mVersion,
                t->mSerLoad!=nullptr,t->mSerSave!=nullptr);
    for (const auto& field:t->mFields)
        std::printf(" %s.%s.%d",field.mName,field.mType->GetName(),field.mOffset);
    std::putchar('\n');
}

static void Setup() {
    Moho::BOUNDS_RegisterReflection();
    Moho::BOUNDS_RegisterReflection();
    types[0]=gpg::RTYPE_Of<gpg::Vector3>();
    types[1]=gpg::RTYPE_Of<gpg::Sphere>();
    for (auto* t:types) Info(t);
    gpg::SER_RunHelpers();
    for (auto* t:types) Info(t);
    floats::Print(Moho::InvalidVector3f());
}

static void Save(FILE* file,gpg::Sphere& source,bool sphere,bool direct) {
    gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
    void* obj=sphere ? static_cast<void*>(&source) : static_cast<void*>(&source.center);
    if (direct) types[sphere]->mSerSave(&a,obj,0,nullptr);
    else a.Write(types[sphere],obj,nullptr);
}

static void Load(FILE* file,gpg::Sphere& target,bool sphere,bool direct) {
    gpg::BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
    void* obj=sphere ? static_cast<void*>(&target) : static_cast<void*>(&target.center);
    if (direct) types[sphere]->mSerLoad(&a,obj,0,nullptr);
    else a.Read(types[sphere],obj,nullptr);
}

#include "boundsreflect_script.inc"

int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 2048,"boundsreflect_port.tmp");
}
