#include "SessionLaunch.h"
#include "GameSessionManager.h"
#include "wldrestart_fixture.h"

namespace wldrestart {
using namespace Moho;
struct Native {
    void Test(Trial t) {
        SessionPhase phase{t.Phase(),false,t.Pending()};
        SessionLaunchQueue queue(phase);
        SessionRestartData restart;
        bool loading=phase.Loading(),active=phase.Active(),playing=phase.Playing(),stopping=phase.Stopping();
        phase.ResumePreparation();
        auto continued=phase.phase;
        phase.phase=t.Phase();
        phase.RequestExit();
        auto afterExit=phase.phase;
        phase.phase=t.Phase();
        phase.RequestRestart();
        Check(phase.phase==t.Phase() && !restart.Begin(queue));
        SessionLaunch source;
        source.mInfo=std::make_shared<LaunchInfoNew>();
        source.mInfo->mArmies.resize(t.Armies());
        for (U j=0;j<t.Armies();++j) source.mInfo->mArmies[j].mCommandSources.Add(t.Source(j));
        for (U j=0;j<t.Players();++j) source.mInfo->mCommandSources.push_back({j,t.Player(j),j});
        source.mName=t.Map();
        source.mLocalIndex=t.Local();
        source.mFlag24=t.Record();
        if (t.Manager()) source.mManager=std::make_shared<GameSessionManager>();
        source.mReplay=true;
        restart.Capture(source);
        Check(!restart.info);
        source.mReplay=false;
        source.mFlag26=true;
        restart.Capture(source);
        Check(!restart.info);
        source.mFlag26=false;
        restart.Capture(source);
        phase.canRestart=bool(restart.info);
        phase.RequestRestart();
        Query(loading,active,playing,stopping,continued,afterExit,phase.pendingExit,phase.phase);
        source.mInfo.reset();
        Check(restart.Begin(queue));
        auto launch=queue.Take();
        Check(launch && launch->mInfo==restart.info && launch->mManager==source.mManager);
        Check(restart.info.use_count()==2 && !launch->mReplay && !launch->mFlag26 && !launch->mLocalIndex);
        auto& sources=restart.info->mCommandSources;
        Check(sources.size()==1 && !sources[0].mIndex && sources[0].mId==~0u);
        Check(launch->mClients->ClientCount()==1);
        auto* client=launch->mClients->LocalClient();
        Check(client && sources[0].mName==client->mNickname);
        auto& armies=restart.info->mArmies;
        for (auto& army:armies)
            Check(army.mCommandSources.Count()==1 && army.mCommandSources.GetNext(~0u)==0);
        Show(phase.phase,launch->mName.c_str(),launch->mFlag24,!!launch->mManager,U(armies.size()),
             client->mNickname.c_str(),client->mIndex,client->mId);
        launch.reset();
        Check(restart.info.use_count()==1);
    }
};
} // namespace wldrestart

int main(int argc,char** argv) { return wldrestart::Run<wldrestart::Native>(argc,argv); }
