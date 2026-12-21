#include "STIEntityVariable.h"
#include "ScmFactory.h"
#include "../gpg/FloatMath.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {
namespace {
using namespace gpg;

void Copy(Vector3& dst,const Vector3& src) {
    dst={LoadX87(src.x),LoadX87(src.y),LoadX87(src.z)};
}
void Copy(VTransform& dst,const VTransform& src) {
    auto& q=src.rotation;
    dst.rotation={LoadX87(q.w),LoadX87(q.x),LoadX87(q.y),LoadX87(q.z)};
    Copy(dst.position,src.position);
}

struct VariableType final : RType {
    VariableType() {                                                           // 0x609810
        RTYPE_Register(&typeid(SSTIEntityVariableData),this,".?AUSSTIEntityVariableData@Moho@@");
    }
    const char* GetName() const override { return "SSTIEntityVariableData"; }
    void Init() override {                                                     // 0x609870
        mSize=sizeof(SSTIEntityVariableData);
        mVersion=2;
        STI_EnableStringMapLifetime();
        Finish();
    }
};

template<class T> void Read(ReadArchive& a,T& x) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&x,&owner);
}
template<class T> void Write(WriteArchive& a,T& x) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&x,&owner);
}

void Load(ReadArchive* archive,void* p,int,RRef*) {                           // 0x60fcd0
    auto& a=*archive;
    auto& v=*static_cast<SSTIEntityVariableData*>(p);
    RRef resource{},mesh{},strings{};
    SER_ReadShared(a,v.mScmResource,&resource);
    ReadMeshPointer(a,v.mMesh,&mesh);
    Read(a,v.mUnknown0C);
    a.ReadInt(&v.mUnknown18);
    for (auto& x:v.mUnknown1C) a.ReadFloat(&x);
    a.ReadBool(&v.mUnknown114);
    a.ReadBool(&v.mUnknown115);
    a.ReadBool(&v.mUnknown116);
    Read(a,v.mTransform28);
    Read(a,v.mTransform44);
    a.ReadFloat(&v.mUnknown60);
    a.ReadFloat(&v.mUnknown64);
    Read(a,v.mUnknown68);
    Read(a,static_cast<fastvector<SSTIEntityAttachInfo>&>(v.mAttachments));
    Read(a,v.mOrnaments);
    Read(a,static_cast<fastvector<SSTIUVManipulatorInfo>&>(v.mUVManipulators));
    a.ReadBool(&v.mUnknown118);
    Read(a,v.mVisibility);
    Read(a,v.mLayer);
    a.ReadBool(&v.mUnknown117);
    Read(a,v.mAttributes);
    a.ReadInt(&v.mUnknown110);
    a.ReadBool(&v.mUnknown119);
    Read(a,v.mUserAnimations);
    ReadSTIStrings(a,v.mStrings,&strings);
    a.ReadBool(&v.mUnknown11A);
}
void Save(WriteArchive* archive,void* p,int,RRef*) {                          // 0x610030
    auto& a=*archive;
    auto& v=*static_cast<SSTIEntityVariableData*>(p);
    RRef resource{},mesh{},strings{};
    SER_WriteShared(a,v.mScmResource,&resource);
    WriteMeshPointer(a,v.mMesh,&mesh);
    Write(a,v.mUnknown0C);
    a.WriteInt(v.mUnknown18);
    for (auto x:v.mUnknown1C) a.WriteFloat(LoadX87(x));
    a.WriteBool(v.mUnknown114);
    a.WriteBool(v.mUnknown115);
    a.WriteBool(v.mUnknown116);
    Write(a,v.mTransform28);
    Write(a,v.mTransform44);
    a.WriteFloat(LoadX87(v.mUnknown60));
    a.WriteFloat(LoadX87(v.mUnknown64));
    Write(a,v.mUnknown68);
    Write(a,static_cast<fastvector<SSTIEntityAttachInfo>&>(v.mAttachments));
    Write(a,v.mOrnaments);
    Write(a,static_cast<fastvector<SSTIUVManipulatorInfo>&>(v.mUVManipulators));
    a.WriteBool(v.mUnknown118);
    Write(a,v.mVisibility);
    Write(a,v.mLayer);
    a.WriteBool(v.mUnknown117);
    Write(a,v.mAttributes);
    a.WriteInt(v.mUnknown110);
    a.WriteBool(v.mUnknown119);
    Write(a,v.mUserAnimations);
    WriteSTIStrings(a,v.mStrings,&strings);
    a.WriteBool(v.mUnknown11A);
}
} // namespace

SSTIEntityVariableData::SSTIEntityVariableData(const SSTIEntityVariableData& other) {
    *this=other;
}

SSTIEntityVariableData& SSTIEntityVariableData::operator=(const SSTIEntityVariableData& other) {
    mScmResource=other.mScmResource;
    mMesh=other.mMesh;
    Copy(mUnknown0C,other.mUnknown0C);
    mUnknown18=other.mUnknown18;
    for (int i=0;i<3;++i) mUnknown1C[i]=gpg::LoadX87(other.mUnknown1C[i]);
    Copy(mTransform28,other.mTransform28);
    Copy(mTransform44,other.mTransform44);
    mUnknown60=gpg::LoadX87(other.mUnknown60);
    mUnknown64=gpg::LoadX87(other.mUnknown64);
    mUnknown68=other.mUnknown68;
    if (this!=&other) {
        mAttachments=other.mAttachments;
        mOrnaments=other.mOrnaments;
        for (auto& o:mOrnaments) {
            Copy(o.mTransform,o.mTransform);
            o.mScale=gpg::LoadX87(o.mScale);
            o.mUnknown2C=gpg::LoadX87(o.mUnknown2C);
        }
        mUVManipulators=other.mUVManipulators;
        mUserAnimations=other.mUserAnimations;
        for (auto& a:mUserAnimations) a.mRate=gpg::LoadX87(a.mRate);
    }
    mVisibility=other.mVisibility;
    mLayer=other.mLayer;
    mStrategicIcon=other.mStrategicIcon;
    mAttributes=other.mAttributes;
    mStrings=other.mStrings;
    mUnknown110=other.mUnknown110;
    mUnknown114=other.mUnknown114;
    mUnknown115=other.mUnknown115;
    mUnknown116=other.mUnknown116;
    mUnknown117=other.mUnknown117;
    mUnknown118=other.mUnknown118;
    mUnknown119=other.mUnknown119;
    mUnknown11A=other.mUnknown11A;
    return *this;
}

void STI_RegisterEntityVariable() {
    STI_RegisterCollections();
    STI_RegisterStringMap();
    SCM_RegisterReflection();
    SIM_RegisterEnums();
    static VariableType type;
    static gpg::SerSaveLoadHelper<SSTIEntityVariableData> serializer(Load,Save);
}
} // namespace Moho
