#include "ai_brain_lua.h"
#include "personality_fixture.h"
#include "../src/moho/AiPersonality.h"
#include "../src/moho/AiPersonalityLua.h"
#include <windows.h>

namespace personality {
using namespace aibrain64;
static LuaInitGroups groups;

struct Native final : SimArmy {
    ScriptState vm;
    Sim sim;
    std::unique_ptr<CAiBrain> brain;
    Sim* GetSim() const override { return const_cast<Sim*>(&sim); }
    CAiBrain* GetBrain() const override { return brain.get(); }
    CArmyStats* GetStats() override { return nullptr; }
    explicit Native(U i) {
        auto* L=vm.Get();
        groups.sim.Apply(L);
        lua_settop(L,0);
        Run(vm,"i="+std::to_string(i)+"\n"+init);
        sim.mLua=L;
        brain=std::make_unique<CAiBrain>(*this);
        auto* self=dynamic_cast<CAiPersonality*>(brain->mPersonality);
        Check(self!=nullptr);
        self->mWeight=Weight(i);
        Check(self->Table().Push());lua_setglobal(L,"owner");
        Check(brain->Table().Push());lua_setglobal(L,"wrong");
    }
    void RunProbe() { Run(vm,probe); }
    U Number(const char* key) {
        auto* L=vm.Get();
        lua_getglobal(L,key);
        Check(lua_type(L,-1)==LUA_TNUMBER);
        U value=floats::Bits(lua_tonumber(L,-1));
        lua_pop(L,1);
        return value;
    }
    void Expire() {
        // The x86 offline loader cannot unwind errors raised by luaL_error.
        Run(vm,R"lua(
            function invalid(v,expected)
                local ok,msg=pcall(moho.aipersonality_methods.GetDifficulty,v)
                assert(not ok and msg==expected)
            end
            invalid({},"Expected a game object. (Did you call with '.' instead of ':'?)")
            invalid(wrong,"Incorrect type of game object.  (Did you call with '.' instead of ':'?)")
        )lua");
        brain.reset();
        Run(vm,"invalid(owner,'Game object has been destroyed')");
        std::puts(Result(vm).c_str());
    }
};
}
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    using namespace personality;
    CAiBrain::RegisterReflection();
    AiPersonalityLuaBindings bindings(groups);
    for (auto* f=groups.sim.First();f;f=f->Next())
        std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
    return Cases<Native>(argc,argv);
}
