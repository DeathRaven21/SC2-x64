#include "unitfire_native.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/EntityDBArchive.h"
#include "../src/moho/KoreLua.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/UnitMotion.h"
#include <algorithm>
#include <vector>
#include <new>

namespace unitfire {
using namespace gpg;
struct Saved : Driver {
    Saved() {
        ENTITYDB_RegisterArchive();
        INFLUENCE_RegisterArchive();
        ARMY_STATS_RegisterReflection();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Shots),RTYPE_Of<RRuleGameRules>());
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        Kore::RegisterSerialization(L);
    }
    std::vector<CTaskStage*> Stages() {
        std::vector<CTaskStage*> stages{&sim.mTaskStage,&sim.mStage958};
        for (auto& stage:army.stages) stages.push_back(&stage);
        for (auto& stage:opposing.stages) stages.push_back(&stage);
        return stages;
    }
    template<class Archive> void Transfer(Archive& a,LuaObject& aim) {
        auto root=[&](RRef ref) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        };
        Kore::LuaArchive session(a,L);
        root(REF_Make(&sim));
        root(REF_Make(sim.mRules));
        root(REF_Make(&bp));
        root(REF_Make(active[0].get()));
        root(REF_Make(&catalog.projectile));
        for (auto* side:sim.mArmies) root(REF_Make(side));
        auto stages=Stages();
        for (auto* stage:stages) root(REF_Make(stage));
        for (auto* side:sim.mArmies) {
            archive_fields::Field(a,*side->GetStats());
            archive_fields::Field(a,*side->GetInfluenceMap());
            archive_fields::Field(a,side->mUnitSets);
        }
        archive_fields::Field(a,db);
        for (auto* stage:stages) archive_fields::Field(a,*stage);
        archive_fields::Field(a,aim);
    }
    void Expose(Unit& u,Unit& other) {
        auto* weapon=u.mAttacker->PrimaryWeapon();
        Check(weapon && weapon->Table().Push());
        Check(CScriptObject::Find(L,-1)==weapon);
        lua_setglobal(L,"weapon");
        Check(u.Table().Push() && CScriptObject::Find(L,-1)==&u);
        lua_setglobal(L,"attacker");
        Check(other.Table().Push() && CScriptObject::Find(L,-1)==&other);
        lua_setglobal(L,"victim");
    }
    void CheckEmpty() {
        Check(!ActiveUnitInstances() && !service.ActiveCount());
        for (auto* side:sim.mArmies) {
            Check(side->mUnitSets.front().mMembers.empty());
            Check(side->GetInfluenceMap()->mLocations.empty());
            auto* count=side->GetStats()->Find("Units_Active");
            Check(!count || count->mValue.load()==0);
        }
    }
    void Checkpoint(Unit*& from,Unit*& other) {
        auto first=from->GetId(),second=other->GetId();
        auto* firstArmy=from->mArmy;
        auto* secondArmy=other->mArmy;
        Expose(*from,*other);
        Check(!vm.Run(R"lua(
__serialize_name_for_object={}
__serialize_object_for_name={}
local function register(t,k)
    __serialize_name_for_object[t]=k
    __serialize_object_for_name[k]=t
end
register(_G,'globals')
register(unit,'unit')
register(weapon.OnCreate,'create')
register(weapon.OnFire,'fire')
register(weapon.OnGotTarget,'target')
register(getmetatable(weapon._c_object),'holder')
old_attacker=attacker
old_weapon=weapon
old_victim=victim
attacker.remember=victim
victim.remember=attacker
)lua","@before"));
        auto file=std::shared_ptr<FILE>(std::tmpfile(),&std::fclose);
        Check(bool(file));
        {
            lua_getglobal(L,"aim");
            LuaObject aim(L,-1);
            lua_pop(L,1);
            BinaryWriteArchive a(file);
            Transfer(a,aim);
        }
        auto size=std::ftell(file.get());
        Check(size>0);
        for (auto* stage:Stages()) stage->DestroyThreads();
        service.~SimSpawnService();
        new (&service) SimSpawnService;
        sim.mSpawn=&service;
        CheckEmpty();
        Check(db.Entries().begin()==db.Entries().end());
        std::rewind(file.get());
        {
            BinaryReadArchive a(file);
            LuaObject aim;
            Transfer(a,aim);
            if (aim.Push()) lua_setglobal(L,"aim");
        }
        Check(std::ftell(file.get())==size);
        Check(db.Find(first) && db.Find(second));
        from=db.Find(first)->AsUnit();
        other=db.Find(second)->AsUnit();
        Check(from && other && from->mArmy==firstArmy && other->mArmy==secondArmy);
        Check(service.ActiveCount()==2 && ActiveUnitInstances()==2);
        for (auto* u:{from,other}) {
            auto& units=u->mArmy->mUnitSets.front().mMembers;
            Check(u->mLifecycle && u->mLifecycle->mIndexed);
            Check(std::find(units.begin(),units.end(),u)!=units.end());
            Check(u->mLifecycle->mInfluence==bool(index%2));
            Check(bool(u->mUnitMotion)==bool(index&2));
            Check(bool(u->mNavigator)==bool(index&2));
            if (u->mUnitMotion) {
                Check(u->mUnitMotion->mUnit==u);
                Check(static_cast<CAiNavigatorImpl*>(u->mNavigator)->GetUnit()==u);
            }
            Check(u->mCommandQueue && u->mCommandQueue->mUnit==u);
            Check(u->mCommandIL && u->mDispatch && u->mDispatchIL);
            Check(u->mLifecycle->mCommandQueue.get()==u->mCommandQueue);
            Check(u->mLifecycle->mDispatch.get()==u->mDispatch);
            Check(u->mLifecycle->mCommandIL.get()==u->mCommandIL);
            Check(u->mLifecycle->mDispatchIL.get()==u->mDispatchIL);
            if (bp.mGeneral.mCapCost>0) {
                auto* count=u->mArmy->GetStats()->Find("Units_Active");
                Check(count && count->mValue.load()==int(units.size()));
            }
        }
        Check(static_cast<CAiAttackerImpl*>(from->mAttacker)->mThread.Get());
        Expose(*from,*other);
        if(vm.Run(R"lua(
assert(IsDestroyed(old_attacker) and IsDestroyed(old_weapon) and IsDestroyed(old_victim))
assert(not IsDestroyed(attacker),'attacker')
assert(not IsDestroyed(weapon),'weapon')
assert(not IsDestroyed(victim),'victim')
assert(weapon.owner==attacker and attacker.remember==victim and victim.remember==attacker)
assert(aim==nil or aim==victim)
__serialize_name_for_object=nil
__serialize_object_for_name=nil
old_attacker=nil
old_weapon=nil
old_victim=nil
)lua","@after")) {std::fprintf(stderr,"%s\n",lua_tostring(L,-1));std::abort();}
    }
    void Test(const Sample&) {
        bp.mGeneral.mCapCost=float(index%2);
        bp.mPhysics.mMotionType=index&2 ? RULEUMT_Land : RULEUMT_None;
        Battle([this](Unit*& from,Unit*& other){ Checkpoint(from,other); });
        CheckEmpty();
        lua_gc(L,LUA_GCCOLLECT,0);
    }
};
} // namespace unitfire
int main(int argc,char** argv) {
    try { return unitspawn::Cases<unitfire::Saved>(argc,argv); }
    catch(const std::exception& e) { std::fprintf(stderr,"worldfire %s\n",e.what()); return 2; }
}
