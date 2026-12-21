#include "EmitterCurve.h"
#include "BlueprintType.h"
#include "MathReflect.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RVectorType.h"

namespace gpg {
template<> struct RFastVectorType<Vector3> final : RType,RIndexed {
    using Points=fastvector<Vector3>;
    RFastVectorType() {                                                        // 0x56a0f0
        RTYPE_Register(&typeid(Points),this,".?AV?$fastvector@V?$Vector3@M@Wm3@@@gpg@@");
    }
    const char* GetName() const override {                                     // 0x5685d0
        static const auto name=STR_Printf("fastvector<%s>",RTYPE_Of<Vector3>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x568670
        mSize=sizeof(Points);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x568690
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),GetCount(ref.mObj));
    }
    const RIndexed* IsIndexed() const override { return this; }                 // 0x568720
    int GetCount(void* p) const override { return int(static_cast<Points*>(p)->size()); }
    void SetCount(void* p,unsigned n) const override {                          // 0x568750
        static_cast<Points*>(p)->resize(n,Vector3{});
    }
    RRef SubscriptIndex(void* p,int i) const override {                         // 0x568770
        return REF_MakeDynamic(&(*static_cast<Points*>(p))[i]);
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0x568dc0
        auto& points=*static_cast<Points*>(p);
        unsigned n=0;
        a->ReadUInt(&n);
        points.resize(n,Vector3{});
        for (auto& v:points) a->Read(RTYPE_Of<Vector3>(),&v,owner);
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0x568e80
        auto& points=*static_cast<Points*>(p);
        a->WriteUInt(unsigned(points.size()));
        for (auto& v:points) a->Write(RTYPE_Of<Vector3>(),&v,owner);
    }
};
} // namespace gpg

namespace Moho {
namespace {
using Points=gpg::fastvector<gpg::Vector3>;
using Keys=std::vector<REmitterCurveKey>;

struct CurveSerializer final : gpg::SerSaveLoadHelper<SEfxCurve> {
    CurveSerializer() : SerSaveLoadHelper(Load,Save) {}                         // 0x1068cb0 / 0x5687e0
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {             // 0x567760 / 0x569a30
        auto& c=*static_cast<SEfxCurve*>(p);
        gpg::RRef first{},second{},keys{};
        a->Read(gpg::RTYPE_Of<Vector2f>(),&c.mMinimum,&first);
        a->Read(gpg::RTYPE_Of<Vector2f>(),&c.mMaximum,&second);
        a->Read(gpg::RTYPE_Of<Points>(),static_cast<Points*>(&c.mKeys),&keys);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {            // 0x567770 / 0x569ae0
        auto& c=*static_cast<SEfxCurve*>(p);
        gpg::RRef first{},second{},keys{};
        a->Write(gpg::RTYPE_Of<Vector2f>(),&c.mMinimum,&first);
        a->Write(gpg::RTYPE_Of<Vector2f>(),&c.mMaximum,&second);
        a->Write(gpg::RTYPE_Of<Points>(),static_cast<Points*>(&c.mKeys),&keys);
    }
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void DefineCurve(BlueprintType<REmitterBlueprintCurve>& type) {                // 0x5680b0
    type.Defaults();                                                          // 0x569450..0x569560
    type.Base<gpg::RObject>();
    type.Field<float>("XRange",offsetof(REmitterBlueprintCurve,mXRange),"Range of X for this curve.");
    type.Field<Keys>("Keys",offsetof(REmitterBlueprintCurve,mKeys),"Keys for this curve.");
}
void DefineKey(BlueprintType<REmitterCurveKey>& type) {                        // 0x568270 / 0x568360
    type.Defaults();                                                          // 0x569560..0x569640
    type.Base<gpg::RObject>();
    type.Field<float>("x",offsetof(REmitterCurveKey,mX),"X pos of this curve.");
    type.Field<float>("y",offsetof(REmitterCurveKey,mY),"Y pos of this curve.");
    type.Field<float>("z",offsetof(REmitterCurveKey,mZ),"Z size of this curve.");
}
#pragma clang diagnostic pop
} // namespace

void EFX_RegisterCurveReflection() {
    MATH_RegisterReflection();
    static BlueprintType<SEfxCurve> runtime("SEfxCurve",".?AUSEfxCurve@Moho@@",nullptr);
    static CurveSerializer serializer;
    gpg::RTYPE_RegisterFastVector<SEfxCurve>(".?AV?$fastvector@USEfxCurve@Moho@@@gpg@@"); // 0x741390
    static BlueprintType<REmitterBlueprintCurve> curve(
        "REmitterBlueprintCurve",".?AVREmitterBlueprintCurve@Moho@@",DefineCurve); // 0x568050
    static BlueprintType<REmitterCurveKey> key(
        "REmitterCurveKey",".?AVREmitterCurveKey@Moho@@",DefineKey);                // 0x568210
    static gpg::RFastVectorType<gpg::Vector3> points;
    gpg::RTYPE_RegisterVector<REmitterCurveKey>(
        ".?AV?$vector@VREmitterCurveKey@Moho@@V?$allocator@VREmitterCurveKey@Moho@@@std@@@std@@");
}

} // namespace Moho
