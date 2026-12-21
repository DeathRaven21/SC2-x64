#include "UnitCommand.h"
#include "SerializedEnum.h"
#include "../gpg/FloatMath.h"
#include <iterator>

namespace Moho {
namespace {
constexpr char prefix[]="UNITCOMMAND_";
constexpr gpg::REnumValue commands[]={
    {UNITCOMMAND_None,"UNITCOMMAND_None"},
    {UNITCOMMAND_Stop,"UNITCOMMAND_Stop"},
    {UNITCOMMAND_Move,"UNITCOMMAND_Move"},
    {UNITCOMMAND_Dive,"UNITCOMMAND_Dive"},
    {UNITCOMMAND_FormMove,"UNITCOMMAND_FormMove"},
    {UNITCOMMAND_BuildSiloNuke,"UNITCOMMAND_BuildSiloNuke"},
    {UNITCOMMAND_BuildSiloEMP,"UNITCOMMAND_BuildSiloEMP"},
    {UNITCOMMAND_BuildSiloAntiNuke,"UNITCOMMAND_BuildSiloAntiNuke"},
    {UNITCOMMAND_BuildSiloRedirectNuke,"UNITCOMMAND_BuildSiloRedirectNuke"},
    {UNITCOMMAND_BuildFactory,"UNITCOMMAND_BuildFactory"},
    {UNITCOMMAND_BuildMobile,"UNITCOMMAND_BuildMobile"},
    {UNITCOMMAND_BuildAssist,"UNITCOMMAND_BuildAssist"},
    {UNITCOMMAND_Attack,"UNITCOMMAND_Attack"},
    {UNITCOMMAND_FormAttack,"UNITCOMMAND_FormAttack"},
    {UNITCOMMAND_Nuke,"UNITCOMMAND_Nuke"},
    {UNITCOMMAND_EMP,"UNITCOMMAND_EMP"},
    {UNITCOMMAND_Teleport,"UNITCOMMAND_Teleport"},
    {UNITCOMMAND_Guard,"UNITCOMMAND_Guard"},
    {UNITCOMMAND_Patrol,"UNITCOMMAND_Patrol"},
    {UNITCOMMAND_Ferry,"UNITCOMMAND_Ferry"},
    {UNITCOMMAND_FormPatrol,"UNITCOMMAND_FormPatrol"},
    {UNITCOMMAND_Reclaim,"UNITCOMMAND_Reclaim"},
    {UNITCOMMAND_Repair,"UNITCOMMAND_Repair"},
    {UNITCOMMAND_Capture,"UNITCOMMAND_Capture"},
    {UNITCOMMAND_TransportLoadUnits,"UNITCOMMAND_TransportLoadUnits"},
    {UNITCOMMAND_TransportReverseLoadUnits,"UNITCOMMAND_TransportReverseLoadUnits"},
    {UNITCOMMAND_TransportUnloadUnits,"UNITCOMMAND_TransportUnloadUnits"},
    {UNITCOMMAND_TransportUnloadSpecificUnits,"UNITCOMMAND_TransportUnloadSpecificUnits"},
    {UNITCOMMAND_DetachFromTransport,"UNITCOMMAND_DetachFromTransport"},
    {UNITCOMMAND_Upgrade,"UNITCOMMAND_Upgrade"},
    {UNITCOMMAND_Script,"UNITCOMMAND_Script"},
    {UNITCOMMAND_AssistCommander,"UNITCOMMAND_AssistCommander"},
    {UNITCOMMAND_KillSelf,"UNITCOMMAND_KillSelf"},
    {UNITCOMMAND_DestroySelf,"UNITCOMMAND_DestroySelf"},
    {UNITCOMMAND_Sacrifice,"UNITCOMMAND_Sacrifice"},
    {UNITCOMMAND_Pause,"UNITCOMMAND_Pause"},
    {UNITCOMMAND_AggressiveMove,"UNITCOMMAND_AggressiveMove"},
    {UNITCOMMAND_FormAggressiveMove,"UNITCOMMAND_FormAggressiveMove"},
    {UNITCOMMAND_AssistMove,"UNITCOMMAND_AssistMove"},
    {UNITCOMMAND_Dock,"UNITCOMMAND_Dock"},
    {UNITCOMMAND_Jump,"UNITCOMMAND_Jump"},
    {UNITCOMMAND_Escort,"UNITCOMMAND_Escort"},
    {UNITCOMMAND_Resurrect,"UNITCOMMAND_Resurrect"},
    {UNITCOMMAND_SetCostume,"UNITCOMMAND_SetCostume"},
    {UNITCOMMAND_OpenVendor,"UNITCOMMAND_OpenVendor"},
    {UNITCOMMAND_Ability,"UNITCOMMAND_Ability"}
};
static_assert(std::size(commands)==UNITCOMMAND_Ability+1);
} // namespace

void UNITCOMMAND_RegisterEnums() {
    detail::RegisterSerializedEnum<EUnitCommandType>(
        "EUnitCommandType",".?AW4EUnitCommandType@Moho@@",prefix,commands);
}

const char* UnitCommandName(EUnitCommandType type) {
    auto i=unsigned(type);
    return i<std::size(commands) ? commands[i].mName+sizeof(prefix)-1 : "Unknown Command";
}

bool IsMovementCommand(EUnitCommandType type) {
    // This is the exact set checked at 0x7a0e1f, 0x7a0e89 and 0x7a0e98.
    // In particular AggressiveMove and FormAggressiveMove are excluded.
    switch (type) {
    case UNITCOMMAND_Move: case UNITCOMMAND_FormMove:
    case UNITCOMMAND_Attack: case UNITCOMMAND_FormAttack:
    case UNITCOMMAND_Patrol: case UNITCOMMAND_FormPatrol:
    case UNITCOMMAND_Guard: case UNITCOMMAND_Jump:
        return true;
    default:
        return false;
    }
}

SUnitCommand::SUnitCommand(const SUnitCommand& other)
    : mId(other.mId),mUnknown04(other.mUnknown04),mUnknown08(other.mUnknown08),
      mType(other.mType),mTarget(other.mTarget),mSecondaryTarget(other.mSecondaryTarget),
      mFormationId(other.mFormationId),mOrientation(Quaternionf::Load(other.mOrientation)),
      mScale(gpg::LoadX87(other.mScale)),mBlueprint(other.mBlueprint),mCells(other.mCells),
      mUnknown70(other.mUnknown70),mUnknown74(other.mUnknown74),
      mUnknown78(gpg::LoadX87(other.mUnknown78)),mUnknown7C(gpg::LoadX87(other.mUnknown7C)),
      mData(other.mData) {
    for (auto* target:{&mTarget,&mSecondaryTarget}) {
        auto& p=target->mPosition;
        p={gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    }
}

void SUnitCommand::SetFormation(int id,const Quaternionf& orientation,float scale) {
    mFormationId=id;
    mOrientation=Quaternionf::Load(orientation);
    mScale=scale;
}
} // namespace Moho
