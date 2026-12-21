#include "unitcontacts_fixture.h"
#include "../src/moho/UnitContacts.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/Prop.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include <windows.h>
extern "C" {
#include <lua.h>
}
namespace unitcontacts {
using namespace Moho;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    STIMap map{64,64};
    gpg::BitArray2D ground{64,64},water{64,64};
    BuildOccupancy space{map,ground,water};
    Sim sim;
    UnitContactIndex index;
    Agent agent;
    Unit unit{&sim};
    Prop props[Count];
    void Bind(CScriptObject& object,const std::string& name) {
        lua_getglobal(L,name.c_str());
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0); // Attach may initialize the LuaRef metatable on its first call.
    }
    Native() {
        space.contacts=&index;
        sim.mOccupancy=&space;
        Check(!vm.Run(Script(),"@fixture"));
        Bind(unit,"walker");
        for (int i=0;i<Count;++i) {
            auto& p=props[i];
            p.mSpatial=std::make_unique<EntitySpatialState>();
            Bind(p,"p"+std::to_string(i));
        }
        agent.mPadding=91;
    }
    void DuringCallback() {
        // A callback can detach another hit and invalidate the current
        // bucket links. An error from it must leave the VM usable.
        lua_pushlightuserdata(L,this);
        lua_pushcclosure(L,[](lua_State* state) {
            auto* self=static_cast<Native*>(lua_touserdata(state,lua_upvalueindex(1)));
            Check(self->Remove(0));
            Check(self->Remove(1));
            return 0;
        },1);
        lua_setglobal(L,"erase");
        Check(!vm.Run("p0.HandleDestructiveCollision=function(self,u) hit(self,u) erase() error('fixture') end","@fixture"));
        for (int i=0;i<3;++i) Add(i,{11,11,10,10,12,12});
        Query(11,11,.5f,1,true);
        Check(Result()=="AuCu");
        Check(Remove(2));
    }
    void Add(int i,Box b) {
        auto& p=props[i];
        p.mVariable.mTransform28.position={b.x,0,b.z};
        p.mSpatial->bounds={{b.loX,800,b.loZ},{b.hiX,900,b.hiZ}};
        Check(index.Attach(p));
    }
    bool Remove(int i) { return index.Detach(props[i]); }
    void Query(float x,float z,float r,U mask,bool use) {
        unit.mNavigationAgent=use ? &agent:nullptr;
        agent.mRadius=r;agent.mPosition={x,0,z};agent.mIndexMask=mask;
        NotifyUnitContacts(unit);
        Check(!lua_gettop(L));
    }
    void Direct(bool withUnit) {
        props[0].HandleDestructiveCollision(withUnit ? &unit:nullptr);
        props[Count-1].ClearContact();
        Add(Count-1,{400,400,400,400,401,401});
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string s=lua_tostring(L,-1);
        lua_pop(L,1);
        Check(!vm.Run("result=''","@fixture"));
        return s;
    }
};
} // namespace unitcontacts
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    unitcontacts::Native{}.DuringCallback();
    return unitcontacts::Run<unitcontacts::Native>(argc,argv);
}
