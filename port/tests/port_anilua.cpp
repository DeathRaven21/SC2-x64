#include "../src/moho/AniLua.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/UnitAnimationLua.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "anilua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace anilua {
using namespace Moho;
using namespace gpg;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    LuaInitGroups groups;
    AniLuaBindings bindings{groups};
    UnitManipulatorBindings methods{groups};
    Sim sim;
    Unit unit{&sim};
    static void Setup() {
        LuaInitGroups groups;
        {
            AniLuaBindings docs(groups);
            UnitManipulatorBindings controls(groups);
            for (auto* f=groups.sim.First();f;f=f->Next())
                std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        }
        Check(!groups.sim.First());
    }
    static void Done() { Check(!CScriptEvent::InstanceCount()); }
    void Run(const char* text) {
        if (vm.Run(text,"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void Start(bool twice) {
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("controller.scm",CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        auto pose=std::make_shared<CAniPose>(1,mesh);
        unit.mActor=std::make_unique<CAniActor>(pose,std::make_shared<CAniPose>(*pose));
        sim.mLua=L;
        CScriptObject::Register(L);
        for (int i=0;i<=int(twice);++i) groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Check(UnitMethods().Get(L).Push());
        lua_setglobal(L,"U");
        Run("unit={}");
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run(setup);
        Show(LookupBone(*unit.mActor,"joint_2"));
        Show(LookupBone(*unit.mActor,"missing"));
        lua_getglobal(L,"sample");
        Show(LookupBone(*unit.mActor,LuaArgument(L,1)));
        lua_pop(L,1);
    }
    void Trace() {
        U count=0;
        auto* head=&unit.mActor->mManipulators;
        for (auto* p=head->mNext;p!=head;p=p->mNext) {
            auto* link=static_cast<IAniManipulator::Link*>(p);
            auto* m=static_cast<CBuilderArmManipulator*>(link->owner);
            Check(++count<=3 && m->mController==unit.mActor.get() && m->mSim==&sim);
            Show(m->mPriority);Show(m->mEnabled);
            for (const auto& bone:m->mBones) Show(bone.flags);
            Show(m->mBones[0].index);Show(m->mBones[1].index);Show(m->mAimBone);
            Print(floats::Bits(m->mYaw));Print(floats::Bits(m->mPitch));
            for (float x:{m->mYawCenter,m->mYawRange,m->mYawStep,m->mPitchCenter,m->mPitchRange,m->mPitchStep})
                Print(floats::Bits(x));
        }
        Check(count==3);
    }
    void Finish(bool errors) {
        Check(unit.mActor->mManipulators.Empty() && !static_cast<IUnit&>(unit).mWeakHead);
        if (errors) {
            Run(checkErrors);
            for (auto* error:failures) Run(error);
        }
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace anilua
int main(int argc,char** argv) { return anilua::Cases<anilua::Native>(argc,argv); }
