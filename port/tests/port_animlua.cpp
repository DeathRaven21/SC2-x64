#include "../src/moho/AnimatorLua.h"
#include "../src/moho/AniLua.h"
#include "../src/moho/AnimationManipulator.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/AnimBlueprint.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "animlua_fixture.h"
#include <windows.h>
extern "C" {
#include <lua.h>
}

namespace animlua {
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
    struct Rules final : RRuleGameRules {
        RRawAnimBlueprint raw{"clip",this},empty{"empty",this};
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
        RRawAnimBlueprint* FindRawAnim(const RResId& id) override {
            return id.mName=="raw"?&raw:id.mName=="empty"?&empty:nullptr;
        }
    } rules;
    ScriptState vm;
    Sim sim;
    RUnitBlueprint bp{"fixture",&rules};
    Unit unit{&sim};
    lua_State* L=vm.Get();
    static void Setup() {
        SCA_RegisterReflection();
        LuaInitGroups groups;
        AniLuaBindings base(groups);
        AnimatorLuaBindings bindings(groups);
        auto* f=groups.sim.First();
        for (int i=0;i<17;++i,f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
    }
    static void Done() {
        AnimControl::ClearBoneCache();
        Check(!CScriptEvent::InstanceCount());
    }
    void Run(const std::string& script) {
        if (vm.Run(script.c_str(),"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    explicit Native(U k) {
        auto mesh=RScmResource::Create("unit.scm",gpg::CopyMemBuffer(scmtest::file.data(),U(scmtest::file.size())));
        Check(mesh && host.clip->Load("clip.sca",gpg::CopyMemBuffer(scatest::file.data(),U(scatest::file.size()))));
        auto pose=std::make_shared<CAniPose>(1,mesh);
        unit.mActor=std::make_unique<CAniActor>(pose,CAniActor::Pose{});
        unit.mConstant.mBlueprint=&bp;
        bp.mPhysics.mMaxSpeed=4;
        unit.mVariable.mTransform28.rotation={1,0,0,0};
        sim.mLua=L;
        sim.mRules=&rules;
        rules.raw.mScaName="clip.sca";
        rules.empty.mScaName="missing.sca";
        CScriptObject::Register(L);
        LuaInitGroups groups;
        AniLuaBindings base(groups);
        AnimatorLuaBindings bindings(groups,&host);
        groups.sim.Apply(L);
        lua_settop(L,0);
        Run("unit={}");
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run(run);
        Run("sample("+std::to_string(k)+")");
    }
    void Trace(U bones) {
        auto* head=&unit.mActor->mManipulators;
        Check(!head->Empty());
        auto* p=static_cast<CAnimationManipulator*>(static_cast<IAniManipulator::Link*>(head->mNext)->owner);
        Check(p->mUnit.Get()==&unit && p->mBoneMask.size()==bones);
        Show(p->mLooping);Show(p->mBySpeed);Show(p->mFlagCB);Show(p->mFlagCC);Show(p->mByDirection);
        Show(floats::Bits(p->mTime));Show(floats::Bits(p->mRate));
        for (bool bit:p->mBoneMask) std::putchar(bit?'1':'0');
    }
    void Finish() {
        // Native guard for an invalid bone. The x86 routine would write beyond the mask.
        auto& ring=unit.mActor->mManipulators;
        auto* p=static_cast<CAnimationManipulator*>(static_cast<IAniManipulator::Link*>(ring.mNext)->owner);
        const auto prior=p->mBoneMask;
        Run("player:SetBoneEnabled('missing',true) player:SetBoneEnabled('missing',false)");
        Check(p->mBoneMask==prior);
        Run("finish() destroy()");
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(unit.mActor->mManipulators.Empty());
    }
};
} // namespace animlua

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return animlua::Cases<animlua::Native>(argc,argv);
}
