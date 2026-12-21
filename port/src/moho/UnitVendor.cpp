#include "CommandInteract.h"
#include "CommandTaskActions.h"
#include "EntityFrameVector.h"
#include "Unit.h"
#include "VendorBlueprint.h"

namespace Moho {
bool CommandTaskActions::ShowVendor(UnitVendor& vendor,CommandUnits&) {          // 0x7da840
    // Construct the two messages first, then queue the ID before the toggle.
    // Opening the scene never counts as a purchase for KillWhenUsed.
    STISceneRequest toggle(0,"vendor",true,nullptr);                            // 0x7dbfb0
    STISceneRequest select(1,"vendor",false,vendor.mBlueprint->mBlueprintId.c_str());
    auto& pending=vendor.mUnit->mSim->mSceneRequests;
    AppendFrameRecord(pending,select);                                         // 0x7dbf20
    AppendFrameRecord(pending,toggle);
    return false;
}
} // namespace Moho
