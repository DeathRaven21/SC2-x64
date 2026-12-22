#include "PlatoonPlanArchive.h"
#include "ArchiveFields.h"
#include "AiLuaEnums.h"
#include "CommandActionReflect.h"
#include "PlatoonBombardment.h"
#include "PlatoonMoveNear.h"
#include "PlatoonNanite.h"
#include "PlatoonSilo.h"
#include "PlatoonStructure.h"
#include "UnitWeapon.h"
#include "Unit.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class T,class A> void Fields(A* a,void* p,int,RRef*) {
    auto& task=*static_cast<T*>(p);
    Field(*a,static_cast<PlatoonTask&>(task));
    if constexpr (std::is_same_v<T,PlatoonMoveNearTask>) {                    // 0x8da820, 0x8da8e0
        Field(*a,task.mGoal);
        Value(*a,task.mRadius);
        Field(*a,task.mSquad);
    } else if constexpr (std::is_base_of_v<PlatoonBombardmentTask,T>) {       // 0x8da9b0, 0x8daae0
        Field(*a,task.mPosition);
        Value(*a,task.mRange);
    } else if constexpr (std::is_same_v<T,PlatoonAntiNukeTask>) {             // 0x8dac10, 0x8daca0
        Field<WeakPtr<Unit>>(*a,task.mLauncher);
        RRef owner{};
        if constexpr (std::is_same_v<A,ReadArchive>) ReadUnitWeapon(*a,task.mWeapon,&owner);
        else WriteUnitWeapon(*a,task.mWeapon,&owner);
    } else if constexpr (std::is_same_v<T,PlatoonRogueNaniteTask>) {          // 0x8daff0, 0x8db080
        Field<WeakPtr<Unit>>(*a,task.mTarget);
        Value(*a,task.mThreshold);
    } else {
        Field<WeakPtr<Unit>>(*a,task.mUnit);
    }
}
template<class T> void Plan(const char* name,const char* descriptor) {
    Register<T,false>(name,descriptor,Fields<T,ReadArchive>,Fields<T,WriteArchive>);
}
} // namespace

void RegisterStructures() {
    AI_LUA_RegisterEnums();
    UnitWeapon::RegisterReflection();
    Plan<PlatoonMoveNearTask>("PlatoonMoveNearTask",".?AVPlatoonMoveNearTask@Moho@@");
    Plan<PlatoonArtilleryTask>("PlatoonArtilleryTask",".?AVPlatoonArtilleryTask@Moho@@");
    Plan<PlatoonTMLTask>("PlatoonTMLTask",".?AVPlatoonTMLTask@Moho@@");
    Plan<PlatoonAntiNukeTask>("PlatoonAntiNukeTask",".?AVPlatoonAntiNukeTask@Moho@@");
    Plan<PlatoonRogueNaniteTask>("PlatoonRogueNaniteTask",".?AVPlatoonRogueNaniteTask@Moho@@");
    Plan<PlatoonMagnetTask>("PlatoonMagnetTask",".?AVPlatoonMagnetTask@Moho@@");
    Plan<PlatoonAegisTask>("PlatoonAegisTask",".?AVPlatoonAegisTask@Moho@@");
    Plan<PlatoonMassFabTask>("PlatoonMassFabTask",".?AVPlatoonMassFabTask@Moho@@");
    Plan<PlatoonIlluminatorTask>("PlatoonIlluminatorTask",".?AVPlatoonIlluminatorTask@Moho@@");
}
} // namespace Moho::plan_archive
