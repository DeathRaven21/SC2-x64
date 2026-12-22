#include "sound_events.h"
#include "UserSound.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "StatValues.h"
#include "UserMeshSight.h"
#include "UserResearch.h"
#include "soundqueue_fixture.h"

namespace soundtest {
struct Mixer final : EventSystem {
    void SetListener(int n,const gpg::Vector3* p,const gpg::Vector3* v,
                     const gpg::Vector3* f,const gpg::Vector3* u) override {
        Check(n==0);
        ListenerData(p,v,f,u);
    }
};

struct Native {
    Mixer system;
    CameraImpl camera{32,32};
    UserArmyContext player{0};
    UserMeshSight sight{player,~0u,~0u,true};
    std::unique_ptr<CUserSoundManagerImpl> host;
    Native() {
        InitEvents(system);
        auto& view=camera.View();
        view.origin={0,0};
        view.size={2,2};
        auto& projection=view.matrices.viewProjection;
        projection={};
        for (int i=0;i<4;++i) projection.row[i][i]=1;
        view.pose.position={2,7,9};
        view.inverseView={};
        view.inverseView.row[1][1]=3;
        view.inverseView.row[2][0]=1;
        view.inverseView.row[2][2]=2;
    }
    ~Native() { Manager().system=nullptr; }

    void Begin(int lod) {
        host=std::make_unique<CUserSoundManagerImpl>();
        if (attempt%3) CameraList::Get().Add(camera);
        camera.distance=31.f+attempt;
        Manager().system=attempt%13?&system:nullptr;
        Manager().settings.verbose=attempt&2;
        Manager().settings.eventDelay=false;
        Manager().settings.enforceVOLimit=false;
        Manager().settings.disabled=false;
        Manager().lod=lod;
        host->logDiscarded=attempt&4;
        host->useScreenPos=!(attempt&8);
        host->listenerYPosMult=attempt%7*.5f;
        for (auto& e:system.events) e.state=1;
        for (U i=0;i<20;++i) {
            Lock(true);
            Queue(i%4);
        }
    }
    void Lock(bool on) {
        if (on) host->Lock();
        else host->Unlock();
        Check(host->Locked()==on);
    }
    void Queue(U count) {
        STISoundRequests values;
        for (U i=0;i<count;++i) {
            auto v=Input(i);
            auto& r=values.emplace_back(v.name);
            r.mKind=v.kind;
            r.mPosition={v.point.x,v.point.y,v.point.z};
            r.mUnknown2C=v.value;
        }
        host->Queue(values);
    }
    void Process(float t) { host->Process(t);Trace(); }
    void Update(float t) {
        host->Update(sight,t);
        auto& stats=EngineStats::Get();
        Check(stats.GetItem("AudioAverageRequests",false)->mValue==host->Average());
        Check(U(stats.GetItem("AudioTotalRequests",false)->mValue)==host->Requests().size());
        Trace();
    }
    void Trace() {
        const auto& queue=host->Requests();
        std::printf(" <%u/%u/%d:",host->Processed(),U(queue.size()),host->Average());
        for (auto& r:queue) std::putchar(r.mFlag35?'1':'0');
        std::putchar('>');
    }
    void End() {
        if (attempt%3) CameraList::Get().Remove(camera);
        host.reset();
    }
};
} // namespace soundtest

int main(int argc,char** argv) { return soundtest::RunQueue<soundtest::Native>(argc,argv); }
