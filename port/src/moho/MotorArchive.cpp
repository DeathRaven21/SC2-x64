#include "MotorArchive.h"
#include "BlueprintType.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

void LoadBase(ReadArchive*,void*,int,RRef*) {}                                // 0x783070
void SaveBase(WriteArchive*,void*,int,RRef*) {}                               // 0x783080

template<class T,class Base> void AddBase(BlueprintType<T>& type,T& sample) {
    auto* info=RTYPE_Of<Base>();
    auto* base=static_cast<Base*>(&sample);
    int offset=int(reinterpret_cast<std::uintptr_t>(base)-reinterpret_cast<std::uintptr_t>(&sample));
    type.AddBase({info->GetName(),info,offset});
}
template<class T> void Describe(BlueprintType<T>& type) {
    T sample;
    AddBase<T,CScriptObject>(type,sample);                                     // 0x784290, 0x7854b0
    AddBase<T,Motor>(type,sample);                                             // 0x7842f0, 0x785510
}
template<class T> void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {
    out->SetUnowned(REF_MakeDynamic(new T),0);                                  // 0x783660, 0x784e80
}

// The archive streams the bases in reverse order from the reflection table.
template<class T> void Load(ReadArchive* a,void* object,int,RRef*) {           // 0x784700, 0x785810
    auto* m=static_cast<T*>(object);
    RRef motor{},script{};
    a->Read(RTYPE_Of<Motor>(),static_cast<Motor*>(m),&motor);
    a->Read(RTYPE_Of<CScriptObject>(),static_cast<CScriptObject*>(m),&script);
    if constexpr (std::is_same_v<T,MotorFallDown>) {
        a->ReadFloat(&m->mHeading);
        a->ReadFloat(&m->mAngle);
    }
    a->ReadFloat(&m->mSpeed);
    if constexpr (std::is_same_v<T,MotorFallDown>) a->ReadBool(&m->mUprooted);
}
template<class T> void Save(WriteArchive* a,void* object,int,RRef*) {          // 0x7847c0, 0x7858a0
    auto* m=static_cast<T*>(object);
    RRef motor{},script{};
    a->Write(RTYPE_Of<Motor>(),static_cast<Motor*>(m),&motor);
    a->Write(RTYPE_Of<CScriptObject>(),static_cast<CScriptObject*>(m),&script);
    if constexpr (std::is_same_v<T,MotorFallDown>) {
        a->WriteFloat(LoadX87(m->mHeading));
        a->WriteFloat(LoadX87(m->mAngle));
    }
    a->WriteFloat(LoadX87(m->mSpeed));
    if constexpr (std::is_same_v<T,MotorFallDown>) a->WriteBool(m->mUprooted);
}
template<class T> void Register(const char* name,const char* descriptor) {
    static BlueprintType<T> type(name,descriptor,Describe<T>);
    static SerConstructHelper<T> create(Construct<T>,[](void* p){delete static_cast<T*>(p);});
    static SerSaveLoadHelper<T> fields(Load<T>,Save<T>);
}
} // namespace

void MOTOR_RegisterReflection() {
    CScriptObject::RegisterReflection();
    static BlueprintType<Motor> motor("Motor",".?AVMotor@Moho@@",nullptr);
    static SerSaveLoadHelper<Motor> base(LoadBase,SaveBase);
    Register<MotorFallDown>("MotorFallDown",".?AVMotorFallDown@Moho@@");
    Register<MotorSinkAway>("MotorSinkAway",".?AVMotorSinkAway@Moho@@");
}
void ReadMotor(ReadArchive& a,std::unique_ptr<Motor>& dst,RRef* owner) {       // 0x76a710
    auto* ptr=a.ReadPointer(owner);
    Motor* motor=nullptr;
    if (ptr->mObj) {
        motor=static_cast<Motor*>(REF_UpcastStatic({ptr->mObj,ptr->mType},RTYPE_Of<Motor>()).mObj);
        ptr->mState=kTrackOwned;
    }
    if (motor!=dst.get()) dst.reset(motor);
}
void WriteMotor(WriteArchive& a,const std::unique_ptr<Motor>& src,RRef* owner) {
    a.WritePointer(REF_MakeDynamic(src.get()),kTrackOwned,owner);               // 0x76a780
}
} // namespace Moho
