#include "UnitUpgradeLua.h"
#include "AiBuilder.h"
#include "AniLuaInternal.h"
#include "CommandQueue.h"
#include "EntityScript.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
void TransferOrders(Unit& from,Unit& to) {
    if (from.mCommandQueue && to.mCommandQueue) {
        auto commands=from.mCommandQueue->mCommands;
        for (auto& link:commands) {
            auto* command=link.Get();
            if (!command) continue;
            if (command->mVariable.mType==UNITCOMMAND_Upgrade &&
                command->mConstant.mBlueprint==to.GetUnitBlueprint()) continue;
            to.mCommandQueue->Append(*command);
        }
    }
    if (from.mBuilder && to.mBuilder) {
        to.mBuilder->ClearCommands();
        for (unsigned i=0;i<from.mBuilder->Commands().size();++i)
            if (auto* command=from.mBuilder->At(int(i))) to.mBuilder->Insert(*command,-1);
    }
}

void TransferFollowers(Unit& from,Unit& to) {
    // Setting a follower's target mutates the old membership list.
    to.SetGuardTarget(from.GuardTarget());
    auto& p=from.mGuardState->position;
    to.mGuardState->position={gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
    auto guards=from.mGuards;
    for (auto* guard:guards.mMembers) guard->AsUnit()->SetGuardTarget(&to);
    to.SetEscortTarget(from.EscortTarget());
    to.mGuardState->escortPosition=from.mGuardState->escortPosition;
    auto escorts=from.mEscorts;
    for (auto* escort:escorts.mMembers) escort->AsUnit()->SetEscortTarget(&to);
}

int NotifyUpgrade(lua_State* L) {                                            // 0x7cf670
    auto* from=Unit::RequireLiveOrExpired(L,1);
    auto* to=Unit::RequireLiveOrExpired(L,2);
    if (!from || !to) throw LuaRuntimeError("Unit upgrade requires two live objects");
    TransferOrders(*from,*to);
    if (auto* army=from->mArmy) {
        ESquadClass squad{};
        if (auto* platoon=army->FindPlatoon(*to,squad)) platoon->Remove(*to);
        if (auto* platoon=army->FindPlatoon(*from,squad)) {
            platoon->Remove(*from);
            platoon->Assign(*to,squad);
        }
    }
    const bool repeat=from->mUnitVariable.mFlags68[8];
    auto& flags=to->mUnitVariable.mFlags68;
    if (flags[8]!=repeat) CallEntityMethod(*to,repeat?"OnStartRepeatQueue":"OnStopRepeatQueue");
    flags[8]=repeat;
    flags[9]=true;
    to->mVariable.mUnknown116=true;
    const auto& hp=from->mVariable.mUnknown1C;
    to->SetHealth(to->mVariable.mUnknown1C[1]*(hp[0]/hp[1]));
    TransferFollowers(*from,*to);
    auto* sim=FindLuaSimulation(L);
    if (to->mArmy && to->mArmy->mVariable.mUnknownB8 && sim)
        sim->QueueUnitUpgrade(from->GetId(),to->GetId());
    return 0;
}

const LuaBinding upgrade{"NotifyUpgrade","NotifyUpgrade(from,to)",ani_lua::Invoke<NotifyUpgrade>};
} // namespace

UnitUpgradeBindings::UnitUpgradeBindings(LuaInitGroups& groups):mNotify(groups.sim,upgrade) {
    Unit::RegisterReflection();
}
} // namespace Moho
