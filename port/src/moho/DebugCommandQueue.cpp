#include "DebugCommandQueue.h"
#include "AiNavigator.h"
#include "CommandQueue.h"
#include "NavigationAgent.h"
#include "NeuralDebug.h"
#include "Sim.h"
#include "SimConsole.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "gpg/ByteString.h"
#include "gpg/Log.h"
#include <climits>

namespace Moho {
const char* NavigationMoveStateName(int state) {
    static constexpr const char* names[]={"StartTurning","Moving","TurningForGroupAtGoal",
        "WaitingForGroupAtGoal","SpeedingThroughGoal","FinishedAtGoal","Stopped","Aborted"};
    return unsigned(state)<8 ? names[state] : "MS_???";
}

namespace {
const char* StatusName(int status) {
    switch (status) {
        case 0: return "Idle";
        case 1: return "Thinking";
        case 2: return "Steering";
        default: return "???";
    }
}
int Truncate(float x) { return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN; }

void GroundMarkers(const Unit& unit,const RUnitBlueprint& bp,draw::DebugDraw& out) {
    const float x=bp.mSizeX*.5f,z=bp.mSizeZ*.5f;
    const auto& t=unit.GetTransform();
    const auto& normal=unit.mUnitMotion->mGroundNormal;
    auto marker=[&](float dx,float dz,unsigned color) {
        auto p=t.rotation.Rotate({dx,0,dz});
        out.Circle(t.position+p,normal,.2f,color,4);
    };
    marker( x, z,0xffff69b4);
    marker(-x, z,0xfffaebd7);
    marker(-x,-z,0xff5f9ea0);
    marker( x,-z,0xffff0000);
    out.Line(t.position,t.position+normal*2.f,normal.y>.9998f ? 0xfffaebd7:0xffff69b4);
}
} // namespace

void PrintDebugCommandQueue(Unit& unit) {
    auto* queue=unit.mCommandQueue;
    if (!queue) {
        gpg::LOG_Printf("Unit:PrintDebugCommandQueue invalid UnitCommandQueue");
        return;
    }
    if (!unit.mSim) return;
    auto& out=unit.mSim->PendingDraw();
    auto* agent=unit.mNavigationAgent;
    auto* bp=unit.GetUnitBlueprint();
    gpg::ByteString text;
    text.Format("moveState[ %s ] navStatus[ %s ]",
                agent ? NavigationMoveStateName(agent->mUnknown28):"no agent",
                StatusName(unit.mNavigator ? int(unit.mNavigator->GetStatus()):-1));
    draw::AddScreenText(out,{50,100},text.Text(),10,0xffffff00);
    text.Format("blueprint[ %s ] UnitCommands[ %d ]:",bp ? bp->mBlueprintId.c_str():"",
                int(queue->mCommands.size()));
    draw::AddScreenText(out,{50,112},text.Text(),10,0xffffff00);
    SIM_RegisterVariables();
    auto* snap=static_cast<TSimConVar<bool>*>(CSimConCommand::Find("ShowUnitSnapToGround"));
    if (snap->Get(*unit.mSim) && bp && unit.mUnitMotion) GroundMarkers(unit,*bp,out);
    int y=126;
    for (unsigned i=0;i<queue->mCommands.size();++i) {
        auto* command=queue->At(i);
        if (!command) continue;
        text.Format("%d - ",int(i));
        text.Append(UnitCommandName(command->mVariable.mType));
        auto target=command->mTarget.Position(false);
        text.AppendFormat(" -> targetPos [%d,%d]",Truncate(target.x),Truncate(target.z));
        draw::AddScreenText(out,{50,float(y)},text.Text(),10,i ? 0xffadd8e6:0xffe0ffff);
        y+=i ? 10:12;
    }
}
} // namespace Moho
