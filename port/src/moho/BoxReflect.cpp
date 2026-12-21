#include "DrawBox.h"
#include "BoundsReflect.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"

namespace Moho {

struct Box3fTypeInfo final : gpg::RType {
    Box3fTypeInfo() {                                                           // 0x49c500
        gpg::RTYPE_Register(&typeid(draw::Box3f),this,".?AV?$Box3@M@Wm3@@");
    }
    const char* GetName() const override { return "Box3f"; }                     // 0x49c570
    void Init() override {                                                      // 0x49c560
        mSize=sizeof(draw::Box3f);
        Finish();
    }
};

struct Box3fSerializer final : gpg::SerSaveLoadHelper<draw::Box3f> {
    Box3fSerializer() : SerSaveLoadHelper(Load,Save) {}                          // 0x49c880, 0x49d7b0
    static void Load(gpg::ReadArchive* archive,void* object,int,gpg::RRef*) {    // 0x49c850, 0x49d800
        auto& box=*static_cast<draw::Box3f*>(object);
        for (auto* v:{&box.center,&box.axis[0],&box.axis[1],&box.axis[2]}) {
            gpg::RRef owner;
            archive->Read(gpg::RTYPE_Of<gpg::Vector3>(),v,&owner);
        }
        for (int i=0;i<3;++i) archive->ReadFloat(&box.extent[i]);
    }
    static void Save(gpg::WriteArchive* archive,void* object,int,gpg::RRef*) {   // 0x49c860, 0x49d910
        auto& box=*static_cast<draw::Box3f*>(object);
        for (auto* v:{&box.center,&box.axis[0],&box.axis[1],&box.axis[2]}) {
            gpg::RRef owner;
            archive->Write(gpg::RTYPE_Of<gpg::Vector3>(),v,&owner);
        }
        for (int i=0;i<3;++i) archive->WriteFloat(gpg::LoadX87(box.extent[i]));
    }
};

void BOX_RegisterReflection() {
    BOUNDS_RegisterReflection();
    static Box3fTypeInfo type;
    static Box3fSerializer serializer;
}

} // namespace Moho
