#include "damage_force.h"
#include "damageactions_fixture.h"
#include "../src/moho/DamageActions.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/NavigationAgent.h"
#include "gpg/Archive.h"

namespace damageactions {
struct Agent final : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Driver : force::World {
    LuaInitGroups groups;
    DamageActionBindings bindings{groups,sim};
    Driver() {
        gpg::SER_RunHelpers();
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());
        lua_setglobal(L,"unit_methods");
        for (auto& unit:units) {
            unit.mArmy=nullptr;
            unit.GetAttributes().mValues[25]=.75f;
        }
        {
            Entity other;
            lua_newtable(L);
            Check(other.CScriptObject::Attach(LuaObject(L,-1)));
            lua_setglobal(L,"expired");
        }
        Check(!vm.Run(install,"@install"));
        Check(!vm.Run("assert(not pcall(Damage,{}, {},e1,2,'bad'))\n"
                      "assert(not pcall(Damage,nil,{},expired,2,'bad'))\n"
                      "assert(not pcall(unit_methods.TakeDamage,e1,nil,2,'bad'))","@invalid"));
    }
    void Step(const Sample& t) {
        Begin(t);
        Agent agent;
        agent.mRadius=t.radius;agent.mCorrection={.25f,-.5f};
        for (auto& unit:units) {
            unit.mVariable.mUnknown1C[0]=94;
            unit.mVariable.mUnknown1C[1]=120;
        }
        if (t.agent) units[t.victim].mNavigationAgent=&agent;
        Check(!vm.Run(t.command.c_str(),"@action"));
        units[t.victim].mNavigationAgent=nullptr;
        for (auto& unit:units) Print(&unit.mVariable.mUnknown1C[0],1);
        Print(&agent.mCorrection,2);Print(&agent.mDirection,2);
        Print(&agent.mCurrentHeading,1);Print(&agent.mHeading,1);
        Check(!CDamage::InstanceCount());
        Trace();
    }
};
} // namespace damageactions
int main(int argc,char** argv) { return damageactions::Cases<damageactions::Driver>(argc,argv); }