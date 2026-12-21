#include "weapon_script.h"
#include "attackrange_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"

namespace attackrange {
using namespace Moho;
struct Notice : Listener<EAiAttackerEvent> {
    void OnEvent(EAiAttackerEvent event) override { Print(U(event)); }
};
struct Probe : CAcquireTargetTask {
    using CAcquireTargetTask::CAcquireTargetTask;
    int Execute() override { std::abort(); }
};
struct Native : weaponvm::Script {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    RUnitBlueprint body{"unit",&spec};
    RWeaponBlueprint bp[2]{{"test",&spec},{"second",&spec}};
    STIMap map{16,16};
    Sim sim;
    Unit owner{&sim},victim{&sim},parent{&sim};
    Entity plain{&sim};
    ReconBlip blip{&sim};
    CUnitMotion motion{victim};
    CAiAttackerImpl a,other;
    Notice observer;
    UnitWeapon* slots[2]{};
    CUnitCommand cmd;
    CUnitCommandQueue queue{&owner};
    Native() : Script(setup) {
        sim.mMap=&map;
        owner.mAttacker=&a;owner.mArmy=&army;a.mUnit=&owner;
        owner.mVariable.mTransform28.position={2,0,2};
        army.mConstant.mIndex=1;
        blip.mPerArmy.resize(2);
        owner.mCommandQueue=&queue;
        parent.mAttacker=&other;
        a.Subscribe(observer);
        Check(owner.CScriptObject::Attach(weapon.Table()));
        for (U n=0;n<2;++n) {
            auto* w=slots[n]=a.mWeapons.emplace_back(std::make_unique<UnitWeapon>()).get();
            bp[n].mMinRadius=n?2:1;bp[n].mMaxRadius=n?5:3;
            bp[n].mHoverOverAttackRange=n?6:2;bp[n].mMaxHeightDiff=1;
            w->InitializeAim(owner,bp[n],nullptr,int(n));
        }
    }
    void Run(const Sample& s) {
        gpg::Vector3 p{s.x,s.y,s.z};
        for (Entity* e:{&plain,static_cast<Entity*>(&blip),static_cast<Entity*>(&victim)}) {
            e->mVariable.mTransform28.position=p;
            e->mVariable.mTransform44.position=p;
            e->mVariable.mLayer=LAYER_Land;e->mConstant.mBlueprint=&body;
        }
        victim.mUnitMotion=s.Bit(13)?&motion:nullptr;
        blip.mSource.Set(s.kind==3?&victim:nullptr);
        blip.mPerArmy[1].mFlags=s.mask;
        owner.mVariable.mUnknown114=s.Building();
        Entity* objects[]{&plain,&victim,&blip,&blip,nullptr};
        Entity* e=objects[s.kind];
        auto& t=other.mDesired;
        t.mType=e?1:2;t.mPosition=p;t.mEntity.Set(e);
        owner.mParent.Set(s.Bit(14)?&parent:nullptr);
        for (U n=0;n<2;++n) {
            auto* w=slots[n];
            bp[n].mAutoInitiateAttackCommand=s.Bit(17);
            bp[n].mTrackingRadius=s.Track(n);bp[n].mManualFire=s.Bit(18+n);
            bp[n].mIgnoreIfDisabled=s.Bit(20+n);w->mEnabled=s.Bit(22+n);
            w->mFlags7C=s.Bit(24+n)?127:0;
            w->mTrajectoryClear=s.Bit(26+n);
            w->mTarget.mEntity.Set(s.Bit(28+n)?e:nullptr);
        }
        Print(a.TrackingRadius());Note(a.CanTarget(e?e:&plain));Note(a.CanTarget(t));
        Note(a.InRange(t));Note(a.InRadius(p));Note(a.TooClose(t));
        Note(a.InRange(nullptr,t));Note(a.InRadius(nullptr,p));
        for (auto* w:slots) {
            Note(a.InRange(w,t));Note(a.InRadius(w,p));Note(a.TrajectoryClear(*w,t));
            Print(U(w->HoverRangeCheck(t)));
            Note(a.ParentTarget(*w)==t.Resolve());
        }
        if (a.SelectWeapon(owner,t)) Note(a.InHoverRange(t));
        queue.mCommands.resize(s.count);
        if (s.count) queue.mCommands[0].Set(s.Bit(10)?&cmd:nullptr);
        if (s.count>1) queue.mCommands[1].Set(s.Bit(11)?&cmd:nullptr);
        cmd.mVariable.mType=EUnitCommandType(s.order);cmd.mTarget=t;
        plain.mVariable.mUnknown115=s.Bit(7);plain.mUnknown1A1=s.Bit(8);
        Probe probe(&a,slots[0]);
        Note(probe.CanInitiateAttack());
        queue.mCommands.clear();
        owner.mUnknown9B2=false;a.AssignFocus(e);
        Note(owner.mUnknown9B2);Note(owner.mBuildTarget.Get()==e);
        Events();
    }
};
} // namespace attackrange
int main(int argc,char** argv) { return attackrange::Cases<attackrange::Native>(argc,argv); }