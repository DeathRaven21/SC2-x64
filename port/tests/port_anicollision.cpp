#include "../src/moho/CollisionManipulator.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/Orientation.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "anicollision_fixture.h"
extern "C" {
#include <lua.h>
}

namespace anicollision {
using namespace Moho;
using namespace gpg;
using Detector=CCollisionManipulator;
struct Native {
    static inline RType* type=nullptr;
    Data d;
    ScriptState vm;
    lua_State* L=vm.Get();
    HeightMap heights{4,4};
    STIMap map{heights};
    Sim sim;
    Unit unit{&sim};
    Detector* m=nullptr;
    static void Setup() {
        LuaInitGroups groups;
        CollisionLuaBindings docs(groups);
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
        sim.mMap=&map;
        auto q=d.Facing();auto p=d.Origin();
        unit.mVariable.mTransform28={{q.w,q.x,q.y,q.z},{p.x,p.y,p.z}};
        d.Fill(heights.Data());
        map.SetWater(d.Water(),d.Level());
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("collider.scm",CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        unit.mActor=std::make_unique<CAniActor>();
        unit.mActor->mPose=std::make_shared<CAniPose>(1,mesh);
    }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic(unit.mActor.get()));
        Detector x;
        x.mController=unit.mActor.get();x.mSim=&sim;
        x.mEnabled=d.Flag(2);
        x.mUnit=d.Flag(3)?&unit:nullptr;
        x.Enable();
        x.EnableTerrainCheck(d.Flag(1));
        for (U j=0;j<4;++j) {
            U bits=d.k*513u+j*0x8000u;
            SAniManipBinding record{int(j),static_cast<unsigned short>(bits),short(bits>>16)};
            x.mBones.InsertRange(x.mBones.end(),&record,&record+1);
        }
        if (!d.Flag(0)) x.Disable();
        if (d.k%3==0) a.Write(type,&x,nullptr);
        else type->mSerSave(&a,&x,0,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&unit));
        a.PreRegister(REF_MakeDynamic(&sim));
        a.PreRegister(REF_MakeDynamic(unit.mActor.get()));
        Detector x;
        if (d.k%3==0) a.Read(type,&x,nullptr);
        else type->mSerLoad(&a,&x,0,nullptr);
        Check(x.mUnit==(d.Flag(3)?&unit:nullptr) && x.mController==unit.mActor.get() && x.mSim==&sim);
        Check(x.mChecking==d.Flag(0) && x.mCheckTerrain==d.Flag(1));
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
        CollisionLuaBindings methods(groups);
        CScriptObject::Register(L);
        groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Run("unit={}");
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run(start);
        auto* head=&unit.mActor->mManipulators;
        Check(!head->Empty() && head->mNext==head->mPrev);
        m=static_cast<Detector*>(static_cast<IAniManipulator::Link*>(head->mNext)->owner);
        Check(m->mUnit==&unit && m->mPriority==99 && m->mBones.size()==3);
        m->mBones[0].extra=short(0xa040);
        if (d.Flag(4)) m->mBones[1].flags&=~0x8000;
    }
    void Tick(U j) {
        if (auto* source=Action(j)) Run(source);
        for (U i=0;i<3;++i) {
            auto* bone=unit.CurrentPose()->Bone(m->mBones[i].index);
            auto p=d.Bone(j,i);
            bone->mWorld.position={p.x,p.y,p.z};
            bone->mFlags&=~CAniPoseBone::Dirty;
            if (!j) floats::Print(draw::Heading(bone->mWorld.position));
        }
        m->Update();
        Emit(m->mChecking);Emit(m->mCheckTerrain);
        for (auto& b:m->mBones) Emit(b.flags|(U(b.extra)<<16));
        Check(!lua_gettop(L));
    }
    void Finish() {
        lua_getglobal(L,"result");
        std::printf(" %s",lua_tostring(L,-1));
        lua_pop(L,1);
        // Exercise the native protected call and the case where the Lua
        // event destroys this detector during its own update.
        unit.mVariable.mTransform28={{1,0,0,0},{}};
        auto* first=unit.CurrentPose()->Bone(0);
        first->mWorld.position={0,-10,0};
        m->Disable();
        m->Enable();
        Run("function unit:OnAnimCollision() error('failure') end");
        m->Update();
        Check(!lua_gettop(L) && !unit.mActor->mManipulators.Empty());
        m->Disable();
        m->Enable();
        Run("function unit:OnAnimCollision() moho.manipulator_methods.Destroy(detector) end");
        m->Update();
        Check(!lua_gettop(L) && unit.mActor->mManipulators.Empty());
    }
};
} // namespace anicollision
int main(int argc,char** argv) {
    return anicollision::Cases<anicollision::Native>(argc,argv,"anicollision64.tmp");
}
