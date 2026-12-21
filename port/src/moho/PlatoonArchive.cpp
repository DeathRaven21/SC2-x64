#include "PlatoonArchive.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishTypes.h"
#include "ArchiveFields.h"
#include "Platoon.h"
#include "PlatoonTask.h"
#include "PlatoonTaskArchive.h"
#include "SimArmyReflect.h"
#include "SimReflect.h"
#include "SimulationEnums.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {              // 0x8490a0
    out->SetUnowned(REF_MakeDynamic(new CPlatoon),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {           // 0x84ae40, 0x84b030
    auto& group=*static_cast<CPlatoon*>(p);
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    auto text=[&](std::string& s) {
        if constexpr (reading) a->ReadString(&s);
        else a->WriteString(s);
    };

    Field(*a,static_cast<CScriptObject&>(group));
    RRef sim{},army{};
    if constexpr (reading) {
        ReadSim(*a,group.mSim,&sim);
        ReadSimArmy(*a,group.mArmy,&army);
        ReadSquads(*a,group);
    } else {
        WriteSim(*a,group.mSim,&sim);
        WriteSimArmy(*a,group.mArmy,&army);
        WriteSquads(*a,group);
    }
    text(group.mTemplateName);
    text(group.mAI);
    TransferUnowned(*a,group.mItem);
    TransferUnowned(*a,group.mSkirmishBase);
    text(group.mUniqueName);
    text(group.mTextBC);
    Value(*a,group.mFlag12D);
    Value(*a,group.mValue104);
    Value(*a,group.mValue108);
    Value(*a,group.mValue10C);
    Value(*a,group.mValue110);
    Value(*a,group.mFlag12F);
    Value(*a,group.mFlag131);
    TransferOwned(*a,group.mController);
    text(group.mTextD8);
    EnumField<EPathMoveType>(*a,group.mValueF4);
    Value(*a,group.mFlag12C);
    text(group.mText134);
    Value(*a,group.mFlag132);
    // The original transfer omits mData and flags 0x12e and 0x130.
}
} // namespace

void PLATOON_RegisterArchive() {
    SQUAD_RegisterArchive();
    PLATOON_RegisterTasks();
    UNIT_RegisterAiLinks();
    ARMY_RegisterSim();
    SIM_RegisterEnums();
    static SerConstructHelper<CPlatoon> create(Construct,[](void* p){delete static_cast<CPlatoon*>(p);});
    static SerSaveLoadHelper<CPlatoon> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho