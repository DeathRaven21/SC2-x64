#include "WorldParticle.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"
#include <type_traits>

namespace Moho {
namespace {

// 0x4bb8f0, 0x4bba10, 0x4bbc00, 0x4bbd20, 0x4bbe40. The enum types
// expose the enum interface but register neither a prefix nor tokens.
template<class T> struct WorldTypeInfo final
    : std::conditional_t<std::is_enum_v<T>,gpg::REnumType,gpg::RType> {
    const char* name;
    WorldTypeInfo(const char* n,const char* descriptor) : name(n) {
        gpg::RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    const void* IsEnumType() const override { return std::is_enum_v<T> ? this : nullptr; }
    void Init() override {
        this->mSize=sizeof(T);
        this->Finish();
    }
};

struct ReadFields {
    gpg::ReadArchive* a;
    void operator()(float& v) const { a->ReadFloat(&v); }
    void operator()(int& v) const { a->ReadInt(&v); }
    void operator()(bool& v) const { a->ReadBool(&v); }
    template<class T> void operator()(T& v) const {                              // 0x4bd270, 0x4bd570
        gpg::RRef owner;
        a->Read(gpg::RTYPE_Of<T>(),&v,&owner);
    }
};
struct WriteFields {
    gpg::WriteArchive* a;
    void operator()(float v) const { a->WriteFloat(gpg::LoadX87(v)); }
    void operator()(int v) const { a->WriteInt(v); }
    void operator()(bool v) const { a->WriteBool(v); }
    template<class T> void operator()(T& v) const {                              // 0x4bd370, 0x4bd5a0
        gpg::RRef owner;
        a->Write(gpg::RTYPE_Of<T>(),&v,&owner);
    }
};

template<class IO> void Fields(IO io,SWorldBeam& b) {                            // 0x4bc530, 0x4bc7c0
    for (auto& pose:b.start) io(pose);
    io(b.separateEnd);
    for (auto& pose:b.end) io(pose);
    io(b.rate);
    for (auto& offset:b.offset) io(offset);
    io(b.width);
    for (auto& color:b.color) io(color);
    for (auto& texture:b.textures) io(texture);
    for (auto& value:b.textureParameters) io(value);
    // The archive never reads or writes textureRepeat.
    io(b.blend);
}

template<class IO> void Fields(IO io,SWorldParticle& p) {                        // 0x4bcaa0, 0x4bcd80
    for (auto& flag:p.flags) io(flag);
    io(p.scale);
    io(p.position);
    io(p.velocity);
    io(p.acceleration);
    io(p.startTime);
    io(p.lifetime);
    for (auto& value:p.parameters) io(value);
    for (auto& texture:p.textures) io(texture);
    io(p.first);
    io(p.second);
    io(p.blend);
    io(p.z);
    for (auto& value:p.extra) io(value);
}

template<class T> struct WorldSerializer final : gpg::SerSaveLoadHelper<T> {
    WorldSerializer() : gpg::SerSaveLoadHelper<T>(Load,Save) {}
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {               // 0x4bc2d0, 0x4bc340, 0x4bc3b0
        auto& v=*static_cast<T*>(p);
        if constexpr (std::is_enum_v<T>) {
            int raw;
            a->ReadInt(&raw);
            v=static_cast<T>(raw);
        } else Fields(ReadFields{a},v);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {              // 0x4bc2f0, 0x4bc360, 0x4bc3d0
        auto& v=*static_cast<T*>(p);
        if constexpr (std::is_enum_v<T>) a->WriteInt(static_cast<int>(v));
        else Fields(WriteFields{a},v);
    }
};

template<class T> void Register(const char* name,const char* descriptor) {
    static WorldTypeInfo<T> type(name,descriptor);
    static WorldSerializer<T> archive;
}
} // namespace

void WORLDPARTICLE_RegisterReflection() {
    TRANSFORM_RegisterReflection();
    PARTICLETEXTURE_RegisterReflection();
    Register<SWorldBeam::BlendMode>("SWorldBeam_BlendMode",".?AW4BlendMode@SWorldBeam@Moho@@");
    Register<SWorldBeam>("SWorldBeam",".?AUSWorldBeam@Moho@@");
    Register<SWorldParticle::BlendMode>("SWorldParticle_BlendMode",".?AW4BlendMode@SWorldParticle@Moho@@");
    Register<SWorldParticle::ZMode>("SWorldParticle_ZMode",".?AW4ZMode@SWorldParticle@Moho@@");
    Register<SWorldParticle>("SWorldParticle",".?AUSWorldParticle@Moho@@");
}

} // namespace Moho
