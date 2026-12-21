#include "CommandTargetReflect.h"
#include "BlueprintType.h"
#include "Entity.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
using namespace gpg;
constexpr REnumValue targetTypes[]={
    {AITARGET_None,"AITARGET_None"},
    {AITARGET_Entity,"AITARGET_Entity"},
    {AITARGET_Ground,"AITARGET_Ground"}
};

void LoadTarget(ReadArchive* a,void* p,int,RRef*) {                           // 0x6a1530, 0x6a2010
    auto& target=*static_cast<CAiTarget*>(p);
    RRef kind{},entity{},point{};
    // The enum helper copies the complete signed int, including unnamed values.
    a->Read(RTYPE_Of<EAiTargetType>(),&target.mType,&kind);
    a->Read(RTYPE_Of<WeakPtr<Entity>>(),static_cast<WeakPtr<Entity>*>(&target.mEntity),&entity);
    a->Read(RTYPE_Of<Vector3>(),&target.mPosition,&point);
    a->ReadInt(&target.mBone);
    a->ReadBool(&target.mMobile);
}

void SaveTarget(WriteArchive* a,void* p,int,RRef*) {                          // 0x6a1540, 0x6a20e0
    auto& target=*static_cast<CAiTarget*>(p);
    RRef kind{},entity{},point{};
    a->Write(RTYPE_Of<EAiTargetType>(),&target.mType,&kind);
    a->Write(RTYPE_Of<WeakPtr<Entity>>(),static_cast<WeakPtr<Entity>*>(&target.mEntity),&entity);
    a->Write(RTYPE_Of<Vector3>(),&target.mPosition,&point);
    a->WriteInt(target.mBone);
    a->WriteBool(target.mMobile);
}
} // namespace

void TARGET_RegisterReflection() {
    Entity::RegisterReflection();
    detail::RegisterSerializedEnum<EAiTargetType>("EAiTargetType",
        ".?AW4EAiTargetType@Moho@@","AITARGET_",targetTypes);                 // 0x6a07d0, 0x6a0890
    static BlueprintType<CAiTarget> target("CAiTarget",".?AVCAiTarget@Moho@@",nullptr);
    static SerSaveLoadHelper<CAiTarget> fields(LoadTarget,SaveTarget);
}
} // namespace Moho
