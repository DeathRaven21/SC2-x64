#include "sound_events.h"
#include "UserSound.h"
#include "UserBounds.h"
#include "UserMeshSight.h"
#include "UserResearch.h"
#include "CameraList.h"
#include "CameraImpl.h"
#include "StatValues.h"
#include "ambientsound_fixture.h"

namespace soundtest {
struct Native {
    CameraImpl camera{32,32};
    UserArmyContext player{0};
    UserArmy army;
    UserMeshSight sight{player,~0u,~0u,true};
    SSTIEntityVariableData data[2];
    UserBounds poses[2];
    AmbientHandle handles[2];
    CUserSoundManagerImpl& host=CUserSoundManagerImpl::Get();
    Native() {
        player.armies.push_back(&army);
        camera.View().origin={0,0};
        camera.View().size={2,2};
        auto& m=camera.View().matrices.viewProjection;
        m={};
        for (int i=0;i<4;++i) m.row[i][i]=1;
    }
    ~Native() { Manager().system=nullptr; }
    void Begin(EventSystem& sys) {
        if (attempt%3) CameraList::Get().Add(camera);
        camera.distance=31.f+attempt;
        sight.focus=attempt%4==1?0:~0u;
        sight.local=attempt%4==2?0:~0u;
        Manager().system=attempt%13?&sys:nullptr;
        Manager().lod=int(attempt%4);
        Manager().settings.disabled=false;
        Manager().settings.eventDelay=false;
        Manager().settings.enforceVOLimit=false;
        host.useScreenPos=!(attempt&4);
        for (int i=0;i<2;++i) {
            auto& d=data[i];
            d.mTransform28.position={.25f*float(attempt%9),.125f*i,1};
            d.mTransform44.position={.25f,-.25f,2};
            poses[i].Invalidate();
            handles[i]=host.CreateAmbient(d,poses[i]);
        }
    }
    void Controls(const std::string& name,float scale) {
        host.SetVolume(name,scale);
        std::printf(" V%08x",Bits(host.GetVolume(name)));
    }
    void Effects(bool value) { host.MuteEffects(value); }
    void Play() { host.Play("F_test");host.JoystickClick(); }
    void Set(int i,int mode,const Tags& tags) {
        data[i].mVisibility=EVisibilityMode(mode);
        data[i].mStrings=std::make_shared<Tags>(tags);
    }
    void Tick(int n) {
        host.TickAmbient();
        auto* item=EngineStats::Get().GetItem("AudioAmbientTotal",false);
        Check(item && item->mValue==n);
    }
    void Frame(float t) { host.UpdateAmbient(sight,t); }
    void End() {
        handles[1].reset();
        handles[0].reset();
        if (attempt%3) CameraList::Get().Remove(camera);
    }
};
} // namespace soundtest
int main(int argc,char** argv) { return soundtest::TestAmbient<soundtest::Native>(argc,argv); }
