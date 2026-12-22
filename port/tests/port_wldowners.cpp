#include "WldSessionLoader.h"
#include "WldMap.h"
#include "GameRulesImpl.h"
#include "gpg/DListNode.h"
#include "wldowners_fixture.h"

namespace wldowners {
using namespace Moho;
struct Native {
    CDiskWatchHost watch;
    std::unique_ptr<CWldSessionLoaderImpl> loader;
    void Begin() {
        loader=std::make_unique<CWldSessionLoaderImpl>();
        Require(loader->Requests().empty() && watch.Empty());
    }
    void Rules(bool present) {
        std::unique_ptr<RRuleGameRulesImpl> rules;
        if (present) rules=RRuleGameRulesImpl::Create("",nullptr,{&watch});
        std::printf("R%d%d",!watch.Empty(),RRuleGameRules::InstanceCount());
        rules.reset();
        Require(watch.Empty() && !RRuleGameRules::InstanceCount());
    }
    void Map(bool present) {
        std::unique_ptr<CWldMap> map;
        if (present) map=std::make_unique<CWldMap>(&watch);
        std::printf("M%d",!watch.Empty());
        map.reset();
        Require(watch.Empty());
    }
    void Task(bool present,bool bind) {
        std::unique_ptr<CBackgroundTask> task;
        SBackgroundTaskState::Work bound;
        if (bind) bound=[this](CBackgroundTaskControl&){ return loader->Ready(); };
        if (present) {
            task=std::make_unique<CBackgroundTask>("pending",SBackgroundTaskState::Work{});
            Require(task->Status()==BackgroundStatus::Pending);
        }
        std::printf("T%d%d",!!task,!!bound);
        task.reset();
    }
    void Unlink(U first,U second) {
        gpg::DListNode ring[6];
        for (U i=1;i<6;++i) ring[i].MoveToTailOf(ring);
        ring[first].Unlink();
        ring[second].Unlink();
        for (auto& node:ring) {
            Require(node.mPrev->mNext==&node && node.mNext->mPrev==&node);
            std::printf("%u",U(node.mNext-ring));
        }
    }
    void End() {
        loader.reset();
        std::puts("");
    }
};
} // namespace wldowners

int main(int argc,char** argv) { return wldowners::Run<wldowners::Native>(argc,argv); }
