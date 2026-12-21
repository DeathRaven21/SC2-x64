#include "TransformReflect.h"
#include "BoundsReflect.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"
#include <cstddef>
#include <limits>

namespace Moho {
namespace {

struct Vector4fTypeInfo final : gpg::RType {
    Vector4fTypeInfo() {                                                        // 0x51c710
        gpg::RTYPE_Register(&typeid(Vector4f),this,".?AVVector4f@Moho@@");
    }
    const char* GetName() const override { return "Vector4f"; }                  // 0x51c7c0
    void Init() override {                                                      // 0x51c770
        mSize=sizeof(Vector4f);
        auto* f=gpg::RTYPE_Of<float>();
        mFields.push_back({"x",f,offsetof(Vector4f,x)});
        mFields.push_back({"y",f,offsetof(Vector4f,y)});
        mFields.push_back({"z",f,offsetof(Vector4f,z)});
        mFields.push_back({"w",f,offsetof(Vector4f,w)});
        Finish();
    }
};

struct QuaternionfTypeInfo final : gpg::RType {
    QuaternionfTypeInfo() {                                                     // 0x51ca60
        gpg::RTYPE_Register(&typeid(Quaternionf),this,".?AV?$Quaternion@M@Wm3@@");
    }
    const char* GetName() const override { return "Quaternionf"; }               // 0x51cb10
    void Init() override {                                                      // 0x51cac0
        mSize=sizeof(Quaternionf);
        auto* f=gpg::RTYPE_Of<float>();
        mFields.push_back({"w",f,offsetof(Quaternionf,w)});
        mFields.push_back({"x",f,offsetof(Quaternionf,x)});
        mFields.push_back({"y",f,offsetof(Quaternionf,y)});
        mFields.push_back({"z",f,offsetof(Quaternionf,z)});
        Finish();
    }
};

// 0x51c8b0, 0x51c8f0, 0x51cc00, 0x51cc40. Both archive formats put
// the scalar last even though it occupies offset zero in Quaternionf.
template<class T> struct FourComponents final : gpg::SerSaveLoadHelper<T> {
    FourComponents() : gpg::SerSaveLoadHelper<T>(Load,Save) {}
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {
        auto& v=*static_cast<T*>(p);
        a->ReadFloat(&v.x);
        a->ReadFloat(&v.y);
        a->ReadFloat(&v.z);
        a->ReadFloat(&v.w);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {
        const auto& v=*static_cast<T*>(p);
        a->WriteFloat(gpg::LoadX87(v.x));
        a->WriteFloat(gpg::LoadX87(v.y));
        a->WriteFloat(gpg::LoadX87(v.z));
        a->WriteFloat(gpg::LoadX87(v.w));
    }
};

struct VTransformTypeInfo final : gpg::RType {
    VTransformTypeInfo() {                                                      // 0x521ea0
        gpg::RTYPE_Register(&typeid(VTransform),this,".?AVVTransform@Moho@@");
    }
    const char* GetName() const override { return "VTransform"; }                // 0x521f30
    void Init() override {                                                      // 0x521f00
        mSize=sizeof(VTransform);
        mFields.push_back({"t",gpg::RTYPE_Of<gpg::Vector3>(),offsetof(VTransform,position)}); // 0x51f3c0
        mFields.push_back({"r",gpg::RTYPE_Of<Quaternionf>(),offsetof(VTransform,rotation)});   // 0x522120
        Finish();
    }
};

struct VTransformSerializer final : gpg::SerSaveLoadHelper<VTransform> {
    VTransformSerializer() : SerSaveLoadHelper(Load,Save) {}                      // 0x522030, 0x5220f0
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {               // 0x522000, 0x522180
        auto& pose=*static_cast<VTransform*>(p);
        gpg::RRef t,r;
        a->Read(gpg::RTYPE_Of<gpg::Vector3>(),&pose.position,&t);
        a->Read(gpg::RTYPE_Of<Quaternionf>(),&pose.rotation,&r);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {              // 0x522010, 0x522200
        auto& pose=*static_cast<VTransform*>(p);
        gpg::RRef t,r;
        a->Write(gpg::RTYPE_Of<gpg::Vector3>(),&pose.position,&t);
        a->Write(gpg::RTYPE_Of<Quaternionf>(),&pose.rotation,&r);
    }
};
} // namespace

void TRANSFORM_RegisterReflection() {
    BOUNDS_RegisterReflection();
    static Vector4fTypeInfo vector;
    static FourComponents<Vector4f> vectorArchive;
    static QuaternionfTypeInfo rotation;
    static FourComponents<Quaternionf> rotationArchive;
    static VTransformTypeInfo pose;
    static VTransformSerializer poseArchive;
}

const Vector4f& ZeroVector4f() {
    static constexpr Vector4f zero{};
    return zero;
}

const Vector4f& InvalidVector4f() {
    constexpr float nan=std::numeric_limits<float>::quiet_NaN();
    static constexpr Vector4f invalid{nan,nan,nan,nan};
    return invalid;
}

} // namespace Moho
