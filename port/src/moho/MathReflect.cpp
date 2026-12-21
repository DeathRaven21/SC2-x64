#include "MathReflect.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"
#include <limits>
#include <cmath>
#include <type_traits>

namespace Moho {
// Preserve the original signed 32-bit sum of squares, including overflow
// before x87 FILD/FSQRT. A negative sum produces an unordered result.
double Vector2i::Length() const {
    return std::sqrt(double(int(unsigned(x)*x+unsigned(y)*y)));
}
double Vector2i::DistanceTo(const Vector2i& b) const {
    return Vector2i{int(unsigned(x)-b.x),int(unsigned(y)-b.y)}.Length();
}

namespace {
constexpr float nan=std::numeric_limits<float>::quiet_NaN();                  // 0x10671e0

// Visit components in archive order, independently of the registry's alphabetic
// sort. The box stores all three minima first. Axes use nested Vector3f records.
template<class T,class F> void Visit(T& v,F f) {
    if constexpr (std::is_same_v<T,AxisAlignedBox3f>) {                       // 0x51ba80
        f("min0",v.low.x); f("min1",v.low.y); f("min2",v.low.z);
        f("max0",v.high.x); f("max1",v.high.y); f("max2",v.high.z);
    } else if constexpr (std::is_same_v<T,VEulers3>) {                        // 0x51d850
        f("Roll",v.roll); f("Pitch",v.pitch); f("Yaw",v.yaw);
    } else if constexpr (std::is_same_v<T,VAxes3>) {                          // 0x51dc50
        f("vX",v.row[0]); f("vY",v.row[1]); f("vZ",v.row[2]);
    } else if constexpr (std::is_same_v<T,VMatrix4>) {
        for (auto& row:v.row) for (float& e:row) f(nullptr,e);
    } else {                                                                 // 0x51bbf0 / 0x51bea0 / 0x51c190
        f("x",v.x); f("y",v.y);
        if constexpr (std::is_same_v<T,Vector3i>) f("z",v.z);
    }
}

template<class T> struct TypeInfo final : gpg::RType {
    const char* name;
    TypeInfo(const char* n,const char* descriptor) : name(n) {
        gpg::RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        // VMatrix4 has no reflected fields even though it serializes 16 floats.
        if constexpr (!std::is_same_v<T,VMatrix4>) {
            T sample{};
            Visit(sample,[&](const char* label,auto& field) {
                using Field=std::remove_reference_t<decltype(field)>;
                auto offset=reinterpret_cast<uintptr_t>(&field)-reinterpret_cast<uintptr_t>(&sample);
                mFields.push_back({label,gpg::RTYPE_Of<Field>(),int(offset)});
            });
        }
        Finish();
    }
};

template<class T> struct Serializer final : gpg::SerSaveLoadHelper<T> {
    Serializer() : gpg::SerSaveLoadHelper<T>(Load,Save) {}
    static void Load(gpg::ReadArchive* a,void* object,int,gpg::RRef*) {
        Visit(*static_cast<T*>(object),[&](const char*,auto& v) {
            using Field=std::remove_reference_t<decltype(v)>;
            if constexpr (std::is_same_v<Field,float>) a->ReadFloat(&v);
            else if constexpr (std::is_same_v<Field,int>) a->ReadInt(&v);
            else {
                gpg::RRef owner;
                a->Read(gpg::RTYPE_Of<Field>(),&v,&owner);                   // 0x51f420
            }
        });
    }
    static void Save(gpg::WriteArchive* a,void* object,int,gpg::RRef*) {
        Visit(*static_cast<T*>(object),[&](const char*,auto& v) {
            using Field=std::remove_reference_t<decltype(v)>;
            if constexpr (std::is_same_v<Field,float>) a->WriteFloat(gpg::LoadX87(v));
            else if constexpr (std::is_same_v<Field,int>) a->WriteInt(v);
            else {
                gpg::RRef owner;
                a->Write(gpg::RTYPE_Of<Field>(),&v,&owner);                  // 0x51f4d0
            }
        });
    }
};

template<class T> void Register(const char* name,const char* descriptor) {
    static TypeInfo<T> type(name,descriptor);
    static Serializer<T> serializer;
}
} // namespace

void MATH_RegisterReflection() {
    Register<AxisAlignedBox3f>("AxisAlignedBox3f",".?AV?$AxisAlignedBox3@M@Wm3@@"); // 0x51b950
    Register<Vector2i>("Vector2i",".?AV?$IVector2@H@Wm3@@");                   // 0x51bb90
    Register<Vector3i>("Vector3i",".?AV?$IVector3@H@Wm3@@");                   // 0x51be40
    Register<Vector2f>("Vector2f",".?AV?$Vector2@M@Wm3@@");                    // 0x51c130
    TRANSFORM_RegisterReflection();
    Register<VEulers3>("VEulers3",".?AVVEulers3@Moho@@");                       // 0x51d7f0
    Register<VAxes3>("VAxes3",".?AVVAxes3@Moho@@");                             // 0x51dbf0
    Register<VMatrix4>("VMatrix4",".?AUVMatrix4@Moho@@");                       // 0x5211d0
}

const Vector2f& InvalidVector2f() {
    static constexpr Vector2f value{nan,nan};
    return value;
}
const gpg::Vector3& InfiniteVector3f() {
    constexpr float inf=std::numeric_limits<float>::infinity();                // 0x10671c0
    static constexpr gpg::Vector3 value{inf,inf,inf};
    return value;
}
const Quaternionf& ZeroQuaternionf() {
    static constexpr Quaternionf value{};
    return value;
}
const Quaternionf& InvalidQuaternionf() {
    static constexpr Quaternionf value{nan,nan,nan,nan};
    return value;
}
const VMatrix4& InvalidMatrix4() {
    // The original initializer table calls 0x10672f0 before 0x1067200.
    static constexpr auto value=[]() {
        VMatrix4 m{};
        for (auto& row:m.row) for (float& e:row) e=nan;
        return m;
    }();
    return value;
}
} // namespace Moho
