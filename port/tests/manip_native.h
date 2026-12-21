#pragma once
#include "../src/moho/AniActor.h"
#include "../src/moho/AniLua.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "manip_probe.h"
#include <windows.h>
extern "C" {
#include <lua.h>
}

namespace maniptest {
using namespace Moho;
using namespace gpg;

template<class T,class Bindings> struct NativeRig {
    static inline RType* type=nullptr;
    U k;
    ScriptState vm;
    lua_State* L=vm.Get();
    Sim sim;
    Unit unit{&sim};
    T* m=nullptr;

    static void Setup() {
        SetErrorMode(0x8003);
        LuaInitGroups groups;
        Bindings docs(groups);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        SER_RunHelpers();
        type=bptest::Describe<T>();
        auto value=type->NewRef();
        Check(value.mObj && value.mType==type);
        value.Delete();
        alignas(T) unsigned char storage[sizeof(T)];
        auto ctor=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
        auto dtor=reinterpret_cast<void(*)(void*)>(type->mFuncs[5]);
        Check(ctor(&value,storage)==&value && value.mObj==storage && value.mType==type);
        dtor(storage);
    }
    static void Done() { Check(!CScriptEvent::InstanceCount()); }
    explicit NativeRig(U i):k(i) {
        sim.mLua=L;
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("rig.scm",CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        unit.mVariable.mScmResource=mesh;
        unit.mActor=std::make_unique<CAniActor>();
        unit.mActor->mPose=std::make_shared<CAniPose>(1,mesh);
    }
    void SaveRig(FILE* f,T& x) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic(unit.mActor.get()));
        x.mController=unit.mActor.get();x.mSim=&sim;
        x.mEnabled=k&4;
        if (k&1) a.Write(type,&x,nullptr);
        else type->mSerSave(&a,&x,0,nullptr);
    }
    void LoadRig(FILE* f,T& x) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&unit));
        a.PreRegister(REF_MakeDynamic(&sim));
        a.PreRegister(REF_MakeDynamic(unit.mActor.get()));
        if (k&1) a.Read(type,&x,nullptr);
        else type->mSerLoad(&a,&x,0,nullptr);
        Check(x.mController==unit.mActor.get() && x.mSim==&sim);
    }
    void Run(const std::string& text) {
        if (vm.Run(text.c_str(),"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
    }
    void CreateRig(const char* script) {
        LuaInitGroups groups;
        AniLuaBindings base(groups);
        Bindings methods(groups);
        CScriptObject::Register(L);
        groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Run("unit={} k="+std::to_string(k));
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run(script);
        auto* head=&unit.mActor->mManipulators;
        Check(!head->Empty() && head->mNext==head->mPrev);
        m=static_cast<T*>(static_cast<IAniManipulator::Link*>(head->mNext)->owner);
        Check(m->mController==unit.mActor.get() && m->mSim==&sim);
    }
    void Finish() {
        Run("moho.manipulator_methods.Destroy(manip)");
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        Check(!lua_gettop(L) && unit.mActor->mManipulators.Empty());
    }
};
} // namespace maniptest
