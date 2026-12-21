#include "../src/moho/AniActor.h"
#include "../src/moho/AnimConsole.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ThreadDispatch.h"
#include "aniactor_fixture.h"

namespace actor {
using namespace Moho;

struct Probe final : IAniManipulator {
    U id;
    bool first;
    Probe(const Sample& s,U i) : id(i),first(s.First(i)) {
        mEnabled=s.Enabled(i);
        mPriority=s.Priority(i);
        for (U j=0;j<3;++j) {
            Bone b{s.Bone(i,j),std::uint16_t(0x8000+i*4+j),0};
            mBones.InsertRange(mBones.end(),&b,&b+1);
        }
    }
    ~Probe() override { Emit(200+id); }
    bool Last() const override { return first; }
    void Update() override { Emit(100+id); }
};

struct Native {
    static void Setup() {
        MainThreadDispatcher().RegisterCurrentThread();
        Console local;
        {
            AnimCommands commands(local);
            for (auto* name:names) {
                auto* c=Console::Get().Find(name);
                Check(c && local.Find(name));
                std::printf("%s %s\n",c->Name(),c->Help());
            }
        }
        for (auto* name:names) Check(!local.Find(name));
        CAniActor actor;
        Check(actor.mPose && !actor.mPrevious);
        draw::DebugDraw empty;
        actor.DrawSkeleton(empty);
        Check(empty.lines.empty() && empty.labels.empty());
    }
    static void Finish() { Check(!CScriptEvent::InstanceCount()); }
    static void Execute(const char* c) { Console::Get().Execute(c); }
    static void Inspect(CAniActor& actor) {
        auto* h=&actor.mManipulators;
        for (auto* p=h->mNext;p!=h;p=p->mNext) {
            auto* m=static_cast<Probe*>(static_cast<IAniManipulator::Link*>(p)->owner);
            Emit(m->id);Emit(m->mPriority);Emit(m->mEnabled);
            for (auto& b:m->mBones) Emit(b.flags);
        }
        std::putchar('/');
    }
    static void Draw(CAniActor& actor) {
        draw::DebugDraw q;
        actor.DrawSkeleton(q);
        Emit(q.lines.size());Emit(q.labels.size());
        for (auto& line:q.lines) scmtest::Words(&line,32);
        for (auto& label:q.labels) {
            scmtest::Words(&label.origin,12);
            Emit(label.height);Emit(label.color);
            std::printf("%s,",label.text.c_str());
        }
    }
    static void Test(const Sample& s) {
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("skeleton.scm",gpg::CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(bool(mesh));
        CAniActor actor;
        *actor.mPose=CAniPose(s.scale,mesh);
        auto* previous=actor.mPose.get();
        actor.AdvancePose();
        Check(actor.mPrevious.get()==previous && actor.mPose.get()!=previous);
        {
            CAniActor other(actor.mPose,actor.mPrevious);
            Check(other.mPose.use_count()==2 && other.mPrevious.use_count()==2);
            other.SetPoses(actor.mPrevious,actor.mPose);
            Check(other.mPose==actor.mPrevious && other.mPrevious==actor.mPose);
            other.SetPoses(actor.mPrevious,actor.mPose);
        }
        Check(actor.mPose.use_count()==1 && actor.mPrevious.use_count()==1);
        Probe* remove=nullptr;
        for (U i=0;i<num;++i) {
            auto* m=new Probe(s,i);
            actor.Insert(*m);
            if (i==s.k%num) remove=m;
        }
        Inspect(actor);
        actor.SetBoneEnabled(s.Index(),false);
        Inspect(actor);
        actor.SetBoneEnabled(s.Pattern(),false);
        Inspect(actor);
        actor.SetBoneEnabled(s.Index(),true);
        actor.SetBoneEnabled("joint_2",true);
        Inspect(actor);
        VTransform transform;
        std::memcpy(&transform,s.world,sizeof s.world);
        actor.Update(transform);
        Draw(actor);
        actor.Destroy(remove);
        actor.Destroy(nullptr);
        Inspect(actor);
        actor.DestroyForBone(s.Index());
        Inspect(actor);
        actor.DestroyForBone(s.Pattern());
        Inspect(actor);
    }
};
} // namespace actor
int main(int argc,char** argv) { return actor::Run<actor::Native>(argc,argv); }
