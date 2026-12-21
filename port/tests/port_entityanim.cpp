#include "../src/moho/Entity.h"
#include "../src/moho/EntityAnimationLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "entityanim_fixture.h"
#include "float_fixture.h"
extern "C" {
#include <lua.h>
}

namespace entityanim {
using namespace Moho;
struct Native {
    struct Host final : ResourceFactoryHost {
        std::shared_ptr<RScaResource> clip=std::make_shared<RScaResource>();
        void Register(ResourceFactoryBase&) override {}
        void Unregister(ResourceFactoryBase&) override {}
        std::shared_ptr<void> Get(const char* name,ResourceWatcher*,gpg::RType*) override {
            if (std::string(name)=="missing.sca") return {};
            Check(std::string(name)=="clip.sca");
            return clip;
        }
    } host;
    ScriptState vm;
    Sim sim;
    Entity actor{&sim};
    lua_State* L=vm.Get();

    static void Setup() {
        SCA_RegisterReflection();
        Entity::RegisterReflection();
    }
    static void Done() {}
    void Script(const std::string& script) {
        if (vm.Run(script.c_str(),"@entityanim")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    Native() {
        sim.mLua=L;
        CScriptObject::Register(L);
        LuaInitGroups groups;
        EntityLuaBindings entities(groups);
        EntityAnimationLuaBindings animations(groups,&host);
        auto* form=groups.sim.First();
        for (int i=0;i<4;++i,form=form->Next())
            std::printf("%s [%s] [%s]\n",form->Name(),form->Category(),form->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Script("actor={}");
        lua_getglobal(L,"actor");
        Check(actor.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Script(script);
    }
    void Tick(int tick) { sim.mTick=tick; }
    void Show() {
        auto& list=actor.mVariable.mUserAnimations;
        std::printf("%zu ",list.size());
        for (auto& info:list) {
            Check(info.mAnimation==host.clip);
            std::printf("%u.%u.%x.%d ",info.mId,info.mStartTick,floats::Bits(info.mRate),int(info.mLooping));
        }
        Check(host.clip.use_count()==long(list.size()+1));
    }
    void Modify(bool found) {
        auto& list=actor.mVariable.mUserAnimations;
        U id=found?list.back().mId:0;
        Check(SetUserThreadAnimationRate(actor,id,-1.25f)==found);
        Check(SetUserThreadAnimationLooping(actor,id,false)==found);
        Check(RemoveUserThreadAnimation(actor,found?list.front().mId:0)==found);
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
};
} // namespace entityanim

int main(int argc,char** argv) { return entityanim::Run<entityanim::Native>(argc,argv); }
