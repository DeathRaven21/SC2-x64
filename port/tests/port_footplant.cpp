#include "../src/moho/FootPlantManipulator.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/Orientation.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/RaisedPlatform.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/LuaVectorMath.h"
#include "blueprint_types.h"
#include "footplant_fixture.h"
extern "C" {
#include <lua.h>
}

namespace footplant {
using namespace Moho;
using namespace gpg;
using Detector=CFootPlantManipulator;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    static inline RType* type=nullptr;
    Data d;
    ScriptState vm;
    lua_State* L=vm.Get();
    HeightMap heights{4,4};
    STIMap map{heights};
    Sim sim;
    Unit unit{&sim},platform{&sim};
    CUnitMotion motion{unit};
    Spec spec;
    RUnitBlueprint bp{"bridge",&spec};
    Detector* m=nullptr;
    static void Setup() {
        LuaInitGroups groups;
        FootPlantLuaBindings docs(groups);
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        for (float angle:{-1.57079637f,1.57079637f,-1.04719758f,1.04719758f,-.78539819f,.78539819f})
            Print(draw::AxisAngle({0,1,0},angle));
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
        d.Fill(heights.Data());
        auto flat=d.Platforms();
        bp.mPhysics.mRaisedPlatforms.assign(flat.begin(),flat.end());
        platform.mConstant.mBlueprint=&bp;
        platform.mVariable.mTransform28.position={.5f,7,.25f};
        if (d.Flag(5)) unit.mUnitMotion=&motion;
        if (d.Flag(6)) motion.mRaisedPlatform.Set(&platform);
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("foot.scm",CopyMemBuffer(bytes.data(),U(bytes.size())));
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
        x.mUnit.Set(d.Flag(3)?&unit:nullptr);
        x.mFoot=2;x.mKnee=1;x.mHip=int(d.k);
        x.mAlternate=d.Flag(1)?-1:3;
        x.mStraightLegs=d.Flag(1);x.mMaxFootFall=-.5f;x.mHalfHeight=d.k*.25f;
        x.mOrientFoot=d.Flag(0);x.mOrientFootAngleMax=30;x.mOrientFootBlendHeight=.25f;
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
        a.PreRegister(REF_MakeDynamic(&sim));
        a.PreRegister(REF_MakeDynamic(unit.mActor.get()));
        Detector x;
        if (d.k%3==0) a.Read(type,&x,nullptr);
        else type->mSerLoad(&a,&x,0,nullptr);
        Check(x.mUnit.Get()==(d.Flag(3)?&unit:nullptr) && x.mController==unit.mActor.get() && x.mSim==&sim);
        Check(x.mStraightLegs==d.Flag(1) && x.mOrientFoot==d.Flag(0));
        Fields(x);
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
        FootPlantLuaBindings methods(groups);
        CScriptObject::Register(L);
        groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Run("unit={}");
        lua_getglobal(L,"unit");
        Check(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run(reject);
        Run(d.Start());
        Run(check);
        auto* head=&unit.mActor->mManipulators;
        Check(!head->Empty() && head->mNext==head->mPrev);
        m=static_cast<Detector*>(static_cast<IAniManipulator::Link*>(head->mNext)->owner);
        Check(m->mUnit.Get()==&unit && !m->mPriority && m->mBones.size()==3);
        Fields(*m);
        for (auto& b:m->mBones) Emit(b.index);
    }
    void Fields(Detector& x) {
        Emit(x.mFoot);Emit(x.mKnee);Emit(x.mHip);Emit(x.mAlternate);
        Emit(x.mStraightLegs);Print(x.mMaxFootFall);Print(x.mHalfHeight);
        Emit(x.mOrientFoot);Print(x.mOrientFootAngleMax);Print(x.mOrientFootBlendHeight);
    }
    void Tick(U j) {
        unit.mVariable.mUnknown115=j==11;
        platform.mVariable.mUnknown115=j==10;
        auto q=d.Q(j);auto p=d.Sample(j);
        Quaternionf rot{q.w,q.x,q.y,q.z};
        Vector3 point{p.x,p.y,p.z};
        Print(draw::Inverse(rot));
        Print(draw::ToLocalPoint({rot,{.25f,1,-.375f}},point));
        Print(TerrainNormal(map,p.x,p.z));
        Print(RaisedPlatformHeight(&platform,point));
        Print(draw::ApproxAcos(j*.0625f));
        for (U i=0;i<4;++i) {
            auto* b=unit.CurrentPose()->Bone(i);
            auto v=d.Local(j,i);
            b->mLocal={{v.q.w,v.q.x,v.q.y,v.q.z},{v.p.x,v.p.y,v.p.z}};
            b->mOffset=b->mLocal;
            b->mFlags=CAniPoseBone::Dirty|CAniPoseBone::Animated;
        }
        m->Update();
        for (U i=0;i<4;++i) {
            auto* b=unit.CurrentPose()->Bone(i);
            Emit(b->mFlags);Print(b->mLocal.rotation);Print(b->mOffset.rotation);
            Print(b->World());
        }
        Check(!lua_gettop(L));
        std::puts("");
    }
    void Finish() {
        Run("moho.manipulator_methods.Destroy(m)");
        Check(unit.mActor->mManipulators.Empty());
        Check(!RaisedPlatformHeight(nullptr,{}));
        auto q=d.Degenerate(1);
        for (U i=0;i<2;++i) {
            auto* b=unit.CurrentPose()->Bone(i);
            auto v=d.Local(0,i);
            v.q=d.Degenerate(i+2);
            b->mLocal={{v.q.w,v.q.x,v.q.y,v.q.z},{v.p.x,v.p.y,v.p.z}};
            b->mOffset=b->mLocal;
            b->mFlags=CAniPoseBone::Dirty|CAniPoseBone::Animated;
            b->Rotate({q.w,q.x,q.y,q.z});
            Print(b->mLocal.rotation);Print(b->mOffset.rotation);
            Print(b->World());
        }
    }
};
} // namespace footplant
int main(int argc,char** argv) {
    return footplant::Cases<footplant::Native>(argc,argv,"footplant64.tmp");
}
