#include "simbeat_native.h"
#include "skirmqueue_fixture.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/Platoon.h"
#include <windows.h>

namespace skirmqueue {
struct Native {
    simbeat::Native world;
    std::unique_ptr<CPlatoon> platoons[count];
    std::unique_ptr<AiSkirmishGlobalUtility> global;
    explicit Native(const Trial& v) : world(v),global(AiSkirmishGlobalUtility::Create(world.sim)) {
        for (auto& p:platoons) p=std::make_unique<CPlatoon>();
        world.sim.mSkirmish=global.get();
    }
    void Request(U j) { Show(global->TrySchedulePlatoon(*platoons[j])); }
    void Expire(U j) { platoons[j]=std::make_unique<CPlatoon>(); }
    void Active(bool active) { global->mActive=active; }
    void Direct() { global->Update(); }
    void Advance(U delta) { world.Advance(delta); }
    U Id(CPlatoon* p) {
        if (!p) return 0;
        for (U j=0;j<count;++j) if (platoons[j].get()==p) return j+1;
        std::abort();
    }
    void TraceQueue() {
        std::putchar('/');
        Show(U(world.sim.mTick));Show(global->mConditionArmy);Show(Id(global->mCurrentPlatoon.Get()));
        Show(global->mPlatoonWait);Show(global->mLastPlatoonTick);
        const auto& queue=global->mPlatoonQueue;
        Show(U(queue.size()));Show(U(queue.capacity()));
        for (const auto& entry:queue) Show(Id(entry.Get()));
        for (const auto& token:platoons) {
            for (auto* p=token->mWeakHead;p;p=p->mNext) {
                if (p==&global->mCurrentPlatoon) { Show(0x88);continue; }
                U index=0;
                while (index<queue.size() && &queue[index]!=p) ++index;
                Check(index<queue.size());
                Show(index+1);
            }
            Show(0);
        }
    }
    void Finish() {
        world.sim.mSkirmish=nullptr;
        global.reset();
        for (auto& p:platoons) Check(!p->mWeakHead);
    }
};
} // namespace skirmqueue

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmqueue::Cases<skirmqueue::Native>(argc,argv);
}
