#include "aim_runtime.h"
#include "../src/moho/AimLua.h"
#include "../src/moho/AniLua.h"
#include "aimlua_fixture.h"

namespace aimtest {
struct Native : NativeRuntime {
    using NativeRuntime::NativeRuntime;
    LuaInitGroups groups;
    AimLuaBindings aim{groups};
    AniLuaBindings base{groups};
    static void Setup() {
        LuaInitGroups groups;
        {
            AimLuaBindings bindings(groups);
            for (auto* f=groups.sim.First();f;f=f->Next())
                std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        }
        Check(!groups.sim.First());
    }
    static void Done() { Check(!CScriptEvent::InstanceCount()); }
    void Run(const char* script) {
        if (vm.Run(script,"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void Bind(bool twice) {
        for (int i=0;i<=int(twice);++i) groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Check(CAimManipulator::Prototype(L).State()==L);
    }
    void Trace() {
        Show(weapon->mAimBone);
        U count=0;
        auto* head=&unit.mActor->mManipulators;
        for (auto* p=head->mNext;p!=head;p=p->mNext) {
            auto* link=static_cast<IAniManipulator::Link*>(p);
            auto* a=static_cast<CAimManipulator*>(link->owner);
            Check(++count<=5 && a->mWeapon.Get()==weapon.get());
            std::printf("[%s]",a->mLabel.c_str());
            Show(a->mPriority);Show(a->mAimEnabled);Show(a->mFrozen);Show(a->mReady);
            Show(a->mBones[0].index);Show(a->mBones[1].index);Show(a->mAimBone);
            Show(a->mResetPoseTime);Show(a->mResetPoseTimer);
            Print(a->mYaw);Print(a->mPitch);Print(a->mHeadingOffset);
            for (float f:{a->mYawCenter,a->mYawRange,a->mYawStep,a->mPitchCenter,a->mPitchRange,a->mPitchStep})
                Print(f);
            a->mReady=true;
        }
        Check(count==5);
    }
    void Finish(bool errors) {
        Check(unit.mActor->mManipulators.Empty() && !weapon->mWeakHead);
        if (errors) for (auto* text:failures) Run(text);
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace aimtest
int main(int argc,char** argv) {
    return aimtest::LuaCases<aimtest::Native>(argc>1?std::atoi(argv[1]):256);
}
