#pragma once
#include "LuaObject.h"
#include "STITarget.h"
#include "SimulationCoords.h"
#include "TransformReflect.h"
#include "gpg/fastvector.h"

namespace Moho {
class REntityBlueprint;

enum EUnitCommandType : int {
    UNITCOMMAND_None=0,
    UNITCOMMAND_Stop=1,
    UNITCOMMAND_Move=2,
    UNITCOMMAND_Dive=3,
    UNITCOMMAND_FormMove=4,
    UNITCOMMAND_BuildSiloNuke=5,
    UNITCOMMAND_BuildSiloEMP=6,
    UNITCOMMAND_BuildSiloAntiNuke=7,
    UNITCOMMAND_BuildSiloRedirectNuke=8,
    UNITCOMMAND_BuildFactory=9,
    UNITCOMMAND_BuildMobile=10,
    UNITCOMMAND_BuildAssist=11,
    UNITCOMMAND_Attack=12,
    UNITCOMMAND_FormAttack=13,
    UNITCOMMAND_Nuke=14,
    UNITCOMMAND_EMP=15,
    UNITCOMMAND_Teleport=16,
    UNITCOMMAND_Guard=17,
    UNITCOMMAND_Patrol=18,
    UNITCOMMAND_Ferry=19,
    UNITCOMMAND_FormPatrol=20,
    UNITCOMMAND_Reclaim=21,
    UNITCOMMAND_Repair=22,
    UNITCOMMAND_Capture=23,
    UNITCOMMAND_TransportLoadUnits=24,
    UNITCOMMAND_TransportReverseLoadUnits=25,
    UNITCOMMAND_TransportUnloadUnits=26,
    UNITCOMMAND_TransportUnloadSpecificUnits=27,
    UNITCOMMAND_DetachFromTransport=28,
    UNITCOMMAND_Upgrade=29,
    UNITCOMMAND_Script=30,
    UNITCOMMAND_AssistCommander=31,
    UNITCOMMAND_KillSelf=32,
    UNITCOMMAND_DestroySelf=33,
    UNITCOMMAND_Sacrifice=34,
    UNITCOMMAND_Pause=35,
    UNITCOMMAND_AggressiveMove=36,
    UNITCOMMAND_FormAggressiveMove=37,
    UNITCOMMAND_AssistMove=38,
    UNITCOMMAND_Dock=39,
    UNITCOMMAND_Jump=40,
    UNITCOMMAND_Escort=41,
    UNITCOMMAND_Resurrect=42,
    UNITCOMMAND_SetCostume=43,
    UNITCOMMAND_OpenVendor=44,
    UNITCOMMAND_Ability=45
};

const char* UnitCommandName(EUnitCommandType);                                 // 0x602b60
bool IsMovementCommand(EUnitCommandType);                                      // 0x603420
void UNITCOMMAND_RegisterEnums();

// The transient record assembled before issuing an order. The two targets
// and cell list become variable data. Formation, blueprint and encoded Lua
// become constant data. The runtime command object has a separate lifetime.
struct SUnitCommand {
    explicit SUnitCommand(EUnitCommandType type=UNITCOMMAND_None) : mType(type) {} // 0x602d50
    SUnitCommand(const SUnitCommand&);                                         // 0x7efff0
    SUnitCommand& operator=(const SUnitCommand&)=default;
    void SetFormation(int id,const Quaternionf&,float scale);                  // 0x602e10

    int mId=-1,mUnknown04=-1,mUnknown08=-1;
    EUnitCommandType mType;
    SSTITarget mTarget{STITARGET_None,{0xf0000000u},{}};
    SSTITarget mSecondaryTarget{STITARGET_None,{0xf0000000u},{}};
    int mFormationId=-1;
    Quaternionf mOrientation{1,0,0,0};
    float mScale=1;
    REntityBlueprint* mBlueprint=nullptr;
    gpg::fastvector_n<SOCellPos,2> mCells;
    int mUnknown70=1,mUnknown74=1;
    float mUnknown78=-1,mUnknown7C=-1;
    LuaObject mData;
};
} // namespace Moho
