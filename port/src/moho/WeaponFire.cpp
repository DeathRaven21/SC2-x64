#include "UnitWeapon.h"
#include "ArmyStats.h"
#include "DrawMath.h"
#include "EntityScript.h"
#include "SimArmy.h"
#include "Unit.h"
#include "WeaponBlueprint.h"

namespace Moho {
void UnitWeapon::OnGotTarget() {
    CallEntityMethod(*this,"OnGotTarget");
}

void UnitWeapon::Fire() {
    if (mUnit->mUnitVariable.mUnknown04[2] || mUnit->HasState(UNITSTATE_InKnockback)) return;
    if (mUnit->mTrackWeaponStats && mUnit->mArmy) {
        auto* stats=mUnit->mArmy->GetStats();
        if (stats) {
            auto prefix="RealTimeStats_"+mUnit->StatsName();
            auto path=prefix+"_Shots_Fired";
            stats->Add(path.c_str(),1);
            int count=StatInteger(*stats->GetItem(path.c_str()));
            stats->Set((prefix+"_Shots_MaxFireRange").c_str(),mBlueprint->mMaxRadius);
            auto v=mTarget.Position(false)-mUnit->GetPosition();
            float distance=float(draw::Sqrt(v.x*v.x+v.y*v.y+v.z*v.z));
            path=prefix+"_Shots_TotalFireRange";
            stats->Add(path.c_str(),distance);
            float total=StatFloat(*stats->GetFloatItem(path.c_str()));
            stats->Set((prefix+"_Shots_AvgFireRange").c_str(),total/float(count));
        }
    }
    // The callback observes the old counter. It can also destroy the weapon.
    ScopedWeakPtr<CScriptObject> alive(this);
    CallEntityMethod(*this,"OnFire");
    if (alive.Get()) ++mAimCounter;
}
} // namespace Moho
