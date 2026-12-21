#include "BoundsReflect.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"
#include <cstddef>
#include <limits>

namespace Moho {

struct Vector3fTypeInfo final : gpg::RType {
    Vector3fTypeInfo() {                                                       // 0x51c3f0
        gpg::RTYPE_Register(&typeid(gpg::Vector3),this,".?AV?$Vector3@M@Wm3@@");
    }
    const char* GetName() const override { return "Vector3f"; }                 // 0x51c490
    void Init() override {                                                     // 0x51c450
        mSize=sizeof(gpg::Vector3);
        auto* type=gpg::RTYPE_Of<float>();
        mFields.push_back({"x",type,offsetof(gpg::Vector3,x)});
        mFields.push_back({"y",type,offsetof(gpg::Vector3,y)});
        mFields.push_back({"z",type,offsetof(gpg::Vector3,z)});
        Finish();
    }
};

struct Vector3fSerializer final : gpg::SerSaveLoadHelper<gpg::Vector3> {
    Vector3fSerializer() : SerSaveLoadHelper(Load,Save) {}                       // 0x51c5f0, 0x51eb80
    static void Load(gpg::ReadArchive* a,void* object,int,gpg::RRef*) {         // 0x51c570
        auto& p=*static_cast<gpg::Vector3*>(object);
        a->ReadFloat(&p.x);
        a->ReadFloat(&p.y);
        a->ReadFloat(&p.z);
    }
    static void Save(gpg::WriteArchive* a,void* object,int,gpg::RRef*) {        // 0x51c5b0
        const auto& p=*static_cast<const gpg::Vector3*>(object);
        a->WriteFloat(gpg::LoadX87(p.x));
        a->WriteFloat(gpg::LoadX87(p.y));
        a->WriteFloat(gpg::LoadX87(p.z));
    }
};

struct Sphere3fTypeInfo final : gpg::RType {
    Sphere3fTypeInfo() {                                                       // 0x49a1c0
        gpg::RTYPE_Register(&typeid(gpg::Sphere),this,".?AV?$Sphere3@M@Wm3@@");
    }
    const char* GetName() const override { return "Sphere3f"; }                 // 0x49a230
    void Init() override {                                                     // 0x49a220
        mSize=sizeof(gpg::Sphere);
        Finish();
    }
};

struct Sphere3fSerializer final : gpg::SerSaveLoadHelper<gpg::Sphere> {
    Sphere3fSerializer() : SerSaveLoadHelper(Load,Save) {}                        // 0x49a410, 0x49b950
    static void Load(gpg::ReadArchive* a,void* object,int,gpg::RRef*) {          // 0x49a3e0, 0x49bee0
        auto& sphere=*static_cast<gpg::Sphere*>(object);
        gpg::RRef owner;
        a->Read(gpg::RTYPE_Of<gpg::Vector3>(),&sphere.center,&owner);
        a->ReadFloat(&sphere.radius);
    }
    static void Save(gpg::WriteArchive* a,void* object,int,gpg::RRef*) {         // 0x49a3f0, 0x49bf40
        auto& sphere=*static_cast<gpg::Sphere*>(object);
        gpg::RRef owner;
        a->Write(gpg::RTYPE_Of<gpg::Vector3>(),&sphere.center,&owner);
        a->WriteFloat(gpg::LoadX87(sphere.radius));
    }
};

void BOUNDS_RegisterReflection() {
    static Vector3fTypeInfo vector;
    static Vector3fSerializer vectorSerializer;
    static Sphere3fTypeInfo sphere;
    static Sphere3fSerializer sphereSerializer;
}

const gpg::Vector3& InvalidVector3f() {
    constexpr float nan=std::numeric_limits<float>::quiet_NaN();
    static constexpr gpg::Vector3 invalid{nan,nan,nan};
    return invalid;
}

} // namespace Moho
