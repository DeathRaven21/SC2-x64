#include "CommandCargoReflect.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandLoadUnits.h"
#include "CommandUnloadUnits.h"
#include "CoordsReflect.h"
#include "CUnitCommand.h"
#include "Unit.h"
#include "gpg/RVectorType.h"
#include <type_traits>

namespace gpg {
// The original stores a 12-byte record. Both resize and deserialization
// check that limit before touching the old vector or allocating storage.
template<> void RVectorType<Moho::CUnitLoadUnits::Candidate>::SetCount(void* p,unsigned count) const {
    auto& v=*static_cast<Vector*>(p);
    if (count>v.size()) Moho::InsertWeakRecords<0x15555555u>(v,v.size(),count-v.size(),{});
    else if (count<v.size()) v.erase(v.begin()+count,v.end());
}

template<> void RVectorType<Moho::CUnitLoadUnits::Candidate>::Load(ReadArchive* a,void* p,int,RRef*) {
    unsigned count=0;
    a->ReadUInt(&count);
    if (count>0x15555555u) throw std::length_error("vector<T> too long");        // 0x6fd980, 0x6fde70
    Vector fresh;
    fresh.reserve(count);
    for (unsigned i=0;i<count;++i) {
        Vector::value_type record;
        RRef owner{};
        a->Read(RTYPE_Of<Vector::value_type>(),&record,&owner);
        fresh.push_back(record);
    }
    fresh.swap(*static_cast<Vector*>(p));
}
} // namespace gpg

namespace Moho {
namespace {
using namespace gpg;
using ani_fields::Field;
using ani_fields::Value;
using SPickUpInfo=CUnitLoadUnits::Candidate;

template<class Task> void Describe(BlueprintType<Task>& type) {
    type.Defaults();
    type.template Base<CCommandTask>();
}

template<class Archive> void Candidate(Archive* a,void* p,int,RRef*) {          // 0x6fe1e0, 0x6fe240
    auto& c=*static_cast<SPickUpInfo*>(p);
    Field<WeakPtr<Unit>>(*a,c.unit);
    Value(*a,c.distanceSquared);
}

template<class Archive> void LoadUnits(Archive* a,void* p,int,RRef*) {         // 0x6ff420, 0x6ff550
    auto& t=*static_cast<CUnitLoadUnits*>(p);
    Field<CCommandTask>(*a,t);
    Field(*a,t.mSelected);
    Field(*a,t.mRemaining);
    Field(*a,t.mCenter);
    Value(*a,t.mLoading);
    Value(*a,t.mInitialCargo);
    Value(*a,t.mTicks);
    Value(*a,t.mTeleporter);
    Value(*a,t.mComplete);
}

template<class Archive> void UnloadUnits(Archive* a,void* p,int,RRef*) {       // 0x6ffb20, 0x6ffc50
    auto& t=*static_cast<CUnitUnloadUnits*>(p);
    Field<CCommandTask>(*a,t);
    Field(*a,t.mGoal);
    Value(*a,t.mRestricted);
    Field(*a,t.mRequested);
    Field(*a,t.mSelected);
    Field<WeakPtr<CUnitCommand>>(*a,t.mCommand);
    // 0x6ffc34. Repeat the approach after restoring an in-flight unload.
    if constexpr (std::is_same_v<Archive,ReadArchive>)
        if (t.mUnknown24==2) t.mUnknown24=1;
}
} // namespace

void COMMAND_RegisterCargoTasks() {
    COMMAND_RegisterBuildTasks();
    ENTITYSET_RegisterReflection();
    COORDS_RegisterReflection();
    CUnitCommand::RegisterReflection();
    static BlueprintType<SPickUpInfo> info("SPickUpInfo",".?AUSPickUpInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SPickUpInfo> fields(Candidate<ReadArchive>,Candidate<WriteArchive>);
    RTYPE_RegisterVector<SPickUpInfo>(
        ".?AV?$vector@USPickUpInfo@Moho@@V?$allocator@USPickUpInfo@Moho@@@std@@@std@@");
    static BlueprintType<CUnitLoadUnits> load("CUnitLoadUnits",".?AVCUnitLoadUnits@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitLoadUnits> loadFields(LoadUnits<ReadArchive>,LoadUnits<WriteArchive>);
    static BlueprintType<CUnitUnloadUnits> unload("CUnitUnloadUnits",".?AVCUnitUnloadUnits@Moho@@",Describe);
    static SerSaveLoadHelper<CUnitUnloadUnits> unloadFields(UnloadUnits<ReadArchive>,UnloadUnits<WriteArchive>);
}
} // namespace Moho
