#include "CommandRefuel.h"
#include "AniManipulatorFields.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "Unit.h"

namespace Moho {
namespace {
using namespace gpg;
template<class Archive> void Refuel(Archive* a,void* p,int,RRef*) {            // 0x6f5bf0, 0x6f5c90
    using namespace ani_fields;
    auto& t=*static_cast<CUnitRefuel*>(p);
    Field<CCommandTask>(*a,t);
    Field<WeakPtr<Unit>>(*a,t.mPlatform);
    Value(*a,t.mReserved);
    Value(*a,t.mCarrier);
}
} // namespace

void COMMAND_RegisterRefuelTask() {
    COMMAND_RegisterBuildTasks();
    static BlueprintType<CUnitRefuel> type("CUnitRefuel",".?AVCUnitRefuel@Moho@@",
        [](BlueprintType<CUnitRefuel>& t) {
            t.Defaults();
            t.Base<CCommandTask>();
        });
    static SerSaveLoadHelper<CUnitRefuel> fields(Refuel<ReadArchive>,Refuel<WriteArchive>);
}
} // namespace Moho
