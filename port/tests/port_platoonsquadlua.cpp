#include "platoonlua_native.h"
#include "platoonsquadlua_fixture.h"
#include "../src/moho/PlatoonSquadLua.h"
#include "../src/moho/PlatoonTask.h"

namespace platoonsquadlua {
using namespace Moho;
struct Native : platoonlua64::World<PlatoonSquadLuaBindings> {
    CTaskStage stage;
    Native() : World(init) {
        game.self.mTaskStages[5]=&stage;
        p[0].mController=std::make_unique<RootPlatoonTask>(p[0]);
        p[0].AddSquad(SQUADCLASS_Artillery,"None");
        for (U j=count;j-->0;) p[0].Assign(units[j],ESquadClass(squad[j]));
    }
    ~Native() {
        p[0].mController.reset();
        game.self.mTaskStages[5]=nullptr;
    }
    void Trial(Scene s) {
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            auto pos=s.Pos(j);
            u.mVariable.mTransform28.position={pos.x,pos.y,pos.z};
            u.mUnitVariable.mUnknown20=s.States(j);
            u.mVariable.mUnknown115=s.Dead(j);
        }
        auto* thread=p[0].mController->mThread;
        thread->mPending=81;
        Run("sample("+std::to_string(s.i)+")");
        std::printf("%u %u %s\n",U(p[0].TaskType()),U(thread->mPending),Result().c_str());
    }
};
} // namespace platoonsquadlua

int main(int argc,char** argv) {
    return platoonsquadlua::Cases<platoonsquadlua::Native>(argc,argv);
}
