#include "../src/moho/BoneEntityManipulator.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "boneentity_fixture.h"
extern "C" {
#include <lua.h>
}

namespace boneentity {
using namespace Moho;
using namespace gpg;
using Detector=CBoneEntityManipulator;
struct Native {
    static inline RType* type=nullptr;
    Data d;
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Unit unit{&sim};
    Entity target{&sim};
    Detector* m=nullptr;
    static void Setup() {
        LuaInitGroups groups;
        BoneEntityLuaBindings docs(groups);
        EntityLuaBindings entities(groups);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        SER_RunHelpers();
        type=bptest::Describe<Detector>();
        auto value=type->NewRef();
        Check(value.mObj && value.mType==type);
        value.Delete();
        alignas(Detector) unsigned char storage[sizeof(Detector)];
        auto ctor=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
        auto dtor=reinterpret_cast<void(*)(void*)>(type->mFuncs[5]);
        Check(ctor(&value,storage)==&value && value.mObj==storage && value.mType==type);
        dtor(storage);
    }
    static void Done() { Check(!CScriptEvent::InstanceCount()); }
    explicit Native(Data in):d(in) {
        sim.mLua=L;
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("attached.scm",CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        unit.mActor=std::make_unique<CAniActor>();
        unit.mActor->mPose=std::make_shared<CAniPose>(1,mesh);
        unit.mVariable.mScmResource=target.mVariable.mScmResource=mesh;
        target.mVariable.mUnknown0C={1,.5f,-1};
        unit.mVariable.mTransform28.position={.25f,1,1.5f};
        Place(0);
    }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        a.PreRegisterOwned(REF_MakeDynamic(&target));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic(unit.mActor.get()));
        Detector x;
        x.mController=unit.mActor.get();x.mSim=&sim;
        x.mEnabled=d.Flag(2);
        x.mUnit.Set(d.Flag(3)?&unit:nullptr);
        x.mTarget.Set(d.Flag(1)?&target:nullptr);
        x.mTargetBone=int(d.k)-2;
        auto p=d.Pivot(0);
        x.SetPivot({p.x,p.y,p.z});
        for (U j=0;j<4;++j) {
            U bits=d.k*513u+j*0x8000u;
            SAniManipBinding record{int(j),static_cast<unsigned short>(bits),short(bits>>16)};
            x.mBones.InsertRange(x.mBones.end(),&record,&record+1);
        }
        if (d.k%3==0) a.Write(type,&x,nullptr);
        else type->mSerSave(&a,&x,0,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&unit));
        a.PreRegister(REF_MakeDynamic(&target));
        a.PreRegister(REF_MakeDynamic(&sim));
        a.PreRegister(REF_MakeDynamic(unit.mActor.get()));
        Detector x;
        if (d.k%3==0) a.Read(type,&x,nullptr);
        else type->mSerLoad(&a,&x,0,nullptr);
        Check(x.mUnit.Get()==(d.Flag(3)?&unit:nullptr) && x.mController==unit.mActor.get() && x.mSim==&sim);
        Check(x.mTarget.Get()==(d.Flag(1)?&target:nullptr));
        Emit(x.mTargetBone);Print(x.mPivot);
        Check(x.mBones.size()==4);
        for (auto& b:x.mBones) Emit(b.flags|(U(b.extra)<<16));
    }
    void Run(const char* text) {
        if (vm.Run(text,"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void Create() {
        LuaInitGroups groups;
        AniLuaBindings base(groups);
        BoneEntityLuaBindings methods(groups);
        EntityLuaBindings entities(groups);
        CScriptObject::Register(L);
        groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Run("unit={AttachBoneToEntityBone=moho.entity_methods.AttachBoneToEntityBone} target={}");
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        lua_getglobal(L,"target");
        Check(target.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run(d.Start());
        Run(check);
        auto* head=&unit.mActor->mManipulators;
        Check(!head->Empty() && head->mNext==head->mPrev);
        m=static_cast<Detector*>(static_cast<IAniManipulator::Link*>(head->mNext)->owner);
        Check(m->mUnit.Get()==&unit && m->mTarget.Get()==&target && !m->mPriority && m->mBones.size()==1);
        Emit(m->mBones[0].index);Emit(m->mTargetBone);
        Emit(unit.BoneCount());Emit(target.BoneCount());
        Trace();
    }
    void Place(U j) {
        auto p=d.Target(j);
        target.mVariable.mTransform28={{p.w,p.x,p.y,p.z},{p.p.x,p.p.y,p.p.z}};
    }
    void Trace() {
        auto* pose=unit.CurrentPose();
        auto* b=pose->Bone(m->mBones[0].index);
        Print(m->mPivot);Emit(b->mFlags);Print(pose->mBoundingRadius);Print(b->World());
    }
    void Tick(U j) {
        Place(j);
        if (auto* action=Change(j)) Run(action);
        if (j==4) {
            auto p=d.Pivot(j);m->SetPivot({p.x,p.y,p.z});
        }
        if (j==5) m->CenterPivot();
        if (j==6) WEAK_InvalidateAll(target.CScriptObject::mWeakHead);
        if (j==8) m->mTarget.Set(&target);
        m->Update();
        Trace();
        Check(!lua_gettop(L));
    }
    void Finish() {
        Run(R"lua(
            local function fails(tag,f,...)
                local ok,e=pcall(f,...)
                assert(not ok and string.find(e,tag,1,true))
            end
            local A=unit.AttachBoneToEntityBone
            local P=moho.BoneEntityManipulator.SetPivot
            fails('Expected a game object',A,unit,1,{},0)
            fails('Incorrect type',A,unit,1,m,0)
            fails('Incorrect type',P,unit,1,2,3)
            moho.manipulator_methods.Destroy(m)
            fails('has been destroyed',P,m)
        )lua");
        Check(unit.mActor->mManipulators.Empty());
        Check(!target.CScriptObject::mWeakHead);
        Run("assert(unit:AttachBoneToEntityBone('missing',target,1)==nil)");
    }
};
} // namespace boneentity
int main(int argc,char** argv) {
    return boneentity::Cases<boneentity::Native>(argc,argv,"boneentity64.tmp");
}
