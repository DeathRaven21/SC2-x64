#include "../src/moho/CAiBrain.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "armyadded_fixture.h"
extern "C" {
#include <lua.h>
}
namespace armyadded {
using namespace Moho;
struct Native {
    struct Army : SimArmy {
        CAiBrain brain;
        CArmyStats* GetStats() override { return nullptr; }
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    };
    struct Spec : ISpec {
        int next=32;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState vm;
    lua_State* L=vm.Get();
    Army army;
    RUnitBlueprint bp[3]={{"a",&spec},{"b",&spec},{"c",&spec}};
    Unit units[count];
    void Attach(CScriptObject& object,const char* name) {
        lua_getglobal(L,name);
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    explicit Native(U n) {
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@armyadded"));
        if (n%11==0) Check(!vm.Run("brain.UnitAddedToArmy=false","@disable"));
        if (n%11==1) Check(!vm.Run("brain.UnitAddedToArmy=function() error('added') end","@errors"));
        Attach(army.brain,"brain");
        army.mUnitSets.resize(3);
        army.mFirstUnitOrdinal=32;army.mLastUnitOrdinal=34;
        for (U j=0;j<3;++j) bp[j].mBlueprintOrdinal=32+j;
        for (U k=0;k<count;++k) {
            units[k].mConstant.mEntity.value=Id(k);
            if (k!=n%17) units[k].mConstant.mBlueprint=bp+k%3;
            Attach(units[k],Name(k).c_str());
        }
    }
    void Change(U i,bool add) {
        if (add) army.UnitAdded(units[i]);
        else army.UnitRemoved(units[i]);
        Check(!lua_gettop(L));
    }
    void Trace() {
        for (auto& set:army.mUnitSets) {
            std::putchar('/');
            for (auto* entry:set.mMembers) std::printf("%x,",entry->mConstant.mEntity.value);
        }
    }
    void End() {
        lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_pop(L,1);
    }
};
} // namespace armyadded
int main(int argc,char** argv) { return armyadded::Cases<armyadded::Native>(argc,argv); }
