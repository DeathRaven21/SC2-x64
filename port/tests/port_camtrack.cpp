#include "camera_region_native.h"
#include "camtrack_fixture.h"
#include "../src/moho/UserEntityPose.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/ScmResource.h"

namespace camtrack {
using namespace Moho;
struct Player : Native {
    UserFrameEntity units[3];
    Player() : Native(true) {
        const auto& file=scmtest::file;
        auto mesh=RScmResource::Create("camera.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(mesh));
        units[0].mPoses[1]=std::make_shared<CAniPose>(1.f,mesh);
        for (U j=0;j<3;++j) {
            units[j].mId=EntId{101+j};
            entities.emplace(101+j,&units[j]);
        }
        entities.emplace(104,nullptr);
    }
    void Start(int i) {
        Native::Start(i);
        entities[101]=&units[0];
        for (int j=0;j<3;++j) units[j].mPosition=Position(i,j);
    }
    void Expire() {
        WEAK_InvalidateAll(units[0].mWeakHead);
        entities[101]=nullptr;
        Check(!c->TrackedEntity());
    }
    void Session(bool active) {
        RegisterCameraMethods(state.Get(),list,active?&entities:nullptr);
    }
    void Record() {
        Native::Record();
        auto* entity=c->TrackedEntity();
        Print(U(c->tracking.subjects.size()));
        Print(entity?entity->mId.value:0u);
        Print(U(c->tracking.bone));
        Print(c->tracking.pitchOffset);
    }
};
} // namespace camtrack

int main(int argc,char** argv) { return camtrack::Test<camtrack::Player>(argc,argv); }
