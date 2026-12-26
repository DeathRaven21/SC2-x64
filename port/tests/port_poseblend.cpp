#include "poseplay_native.h"
#include "poseblend_fixture.h"
#include "../src/moho/AnimConsole.h"
#include "../src/moho/ThreadDispatch.h"

namespace poseplay {
struct BlendDriver : Native {
    using Native::Native;
    struct Camera : AnimCamera {
        float distance=0;
        float Distance(const gpg::Vector3& p) const override {
            ReadCameraPosition(&p);
            return distance;
        }
        void Viewport(draw::Point2& origin,draw::Point2& size) const override {
            float a[2],b[2];
            ReadViewport(a,b);
            origin={a[0],a[1]};
            size={b[0],b[1]};
        }
    } camera;
    static void Setup() {
        Native::Setup();
        MainThreadDispatcher().RegisterCurrentThread();
        Console local;
        {
            AnimCommands handlers(local);
            for (auto name:commands) {
                auto* c=Console::Get().Find(name);
                Check(c && local.Find(name));
                if (!binary) std::printf("%s %s\n",c->Name(),c->Help());
            }
        }
        for (auto name:commands) Check(!local.Find(name));
        if (!binary) Settings();
    }
    static void Execute(const char* c) { Console::Get().Execute(c); }
    static void Settings() {
        Emit(AnimSettings::disable);
        Emit(Bits(AnimSettings::skeletalLodBias));
        Emit(AnimSettings::disableSkeletalLOD);
        Emit(AnimSettings::disableSparseSampling);
        Emit(AnimSettings::disableManipulatorInput);
        Step();
    }
    void Bone(U side,U i,U flags,const float* x) {
        auto& bone=(side==0 ? a : side==1 ? b : out).mBones[i];
        bone.mFlags=std::uint8_t(flags);
        std::memcpy(&bone.mOffset,x,28);
    }
    void Poses(float start,float end) {
        a.mBoundingRadius=start;
        b.mBoundingRadius=end;
        out.mTransform.position={12.5f,-55.f,3.25f};
    }
    void Scaffold(Source live,const float* position) {
        auto door=std::make_shared<RScaResource>();
        Check(door->Load(doorName,gpg::CopyMemBuffer(file.data(),U(file.size()))));
        Add(0,live,door);
        Check(a.mControls.size()==2);
        Emit(U(a.mControls[0]->mId));
        Emit(U(a.mControls[1]->mId));
        a.mTransform={{1.f,-0.f,-0.f,-0.f},{position[0],position[1],position[2]}};
        for (U i:scaffoldBones) {
            auto& bone=a.mBones[i];
            Check(a.Blend(int(i),a.mControls,bone.mLocal));
            Emit(&bone.mLocal,7);
            Emit(&bone.World(),7);
        }
        Check(a.RemoveControl(live.id));
    }
    void Raw(U i) {
        VTransform result{};
        Emit(out.Blend(i,out.mControls,result));
        Emit(&result,7);
    }
    void Sample(U i,float total) {
        VTransform result{};
        Emit(out.Sample(i,total,result));
        Emit(&result,7);
    }
    void Update() { out.Update(); }
    void Mix(float distance,float total,float f,int count) {
        camera.distance=distance;
        out.InterpolateBones(total,f,a,b,count,distance==noCamera ? nullptr : &camera);
    }
    void Play(float distance,float f,int count,U tick) {
        camera.distance=distance;
        out.Interpolate(f,a,b,count,tick,distance==noCamera ? nullptr : &camera);
    }
    void Skin(int index,float scale) {
        SkinMatrix m;
        std::memset(&m,0x54,sizeof m);
        Emit(out.GetSkinMatrix(index,scale,m));
        Emit(&m,12);
    }
    void Output() {
        VTransform fallback{};
        Check(!out.Blend(0,AnimControls{nullptr},fallback));
        auto expected=out.mBones[0].BindTransform();
        Check(!std::memcmp(&fallback,&expected,sizeof expected));
        Check(!out.Sample(-1,1.f,fallback));
        Emit(Bits(out.mBoundingRadius));
        for (auto& bone:out.mBones) {
            Emit(bone.mFlags);
            Emit(&bone.mLocal,7);
            Emit(&bone.mOffset,7);
            Emit(&bone.World(),7);
        }
    }
};
}
int main(int argc,char** argv) {
    using namespace poseplay;
    return RunBlends<BlendDriver>(argc,argv);
}
