#include "ClientManager.h"
#include "GameRules.h"
#include "SessionLaunch.h"
#include "ScriptState.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "GSMCallbacks.h"
#include "GSMConnection.h"
#include "GSMScoreServices.h"
#include "GameSessionManager.h"
#include "gsmscores_fixture.h"
extern "C" {
#include <lua.h>
}

namespace gsmscores {
using namespace Moho;
static void Report(char event,const GSMPlayerScore& s) {
    Output(event,s.player,s.survived,s.team,Bits(s.totalScore),Bits(s.timePlayed),Bits(s.experienceEarned));
}
static ArmyScoreTable Scores(Trial t,bool final) {
    ArmyScoreTable scores;
    for (U j=0;j<3;++j) if (t.Present(j,final)) {
        auto& values=scores[j];
        for (U k=0;k<4;++k) if (t.Has(j,k,final)) values[labels[k]]=t.Value(j,k,final);
    }
    return scores;
}
struct Native {
    CClientManagerImpl clients{0,0,false};
    CMarshaller sink{clients};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    ScriptState vm;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        void UpdateState(lua_State*) override { std::abort(); }
    } rules;
    UserArmy armies[3];
    std::unique_ptr<UserFrameReceiver> world;
    UserFrameServices frames;
    std::shared_ptr<GSMConnection> link=std::make_shared<GSMConnection>();
    std::shared_ptr<GameSessionManager> manager;
    std::shared_ptr<GSMScoreServices> services=std::make_shared<GSMScoreServices>();
    GSMCallbacks routes{link};
    ArmyScoreTable scores;

    explicit Native(Trial t):scores(Scores(t,true)) {
        Check(!vm.Run(script,"@fixture"));
        view.lua=vm.Get();
        view.army=t.Focus();
        orders.rules=&rules;
        world=std::make_unique<UserFrameReceiver>(orders,128,128);
        SimFrame f;
        f.mFocusArmy=t.Focus();
        f.mArmyStatsSyncRequested=true;
        f.mArmyScores=Scores(t,false);
        world->Apply(f);
        world->Player().armies={nullptr,nullptr,nullptr};
        GSMGameData game;
        game.mUnknownDD=t.Campaign();
        for (U j=0;j<3;++j) {
            auto& p=game.mPlayers.emplace(t.Slot(j),GSMPlayerData{})->second;
            p.mId=t.User(j);
            p.mUnknown10=j+11;
            p.mUnknown14=j;
            p.mUnknown24=t.Team(j);
            p.mUnknown28=t.Slot(j);
            p.mUnknown2A=t.Human(j);
            p.mUnknown2B=t.Observer(j);
            armies[j].mVariable.mUnknown160=t.Defeated(j);
            if (t.Army(j)) world->Player().armies[j]=&armies[j];
        }
        manager=GameSessionManager::Create(game,11+t.Local());
        if (t.Attached()) Check(link->Attach(manager.get()));
        Check(manager->AddListener(13,[](const auto& event) {
            Check(event.kind==13);
            std::printf(" E");
            return true;
        }));
        services->world=t.World()?world.get():nullptr;
        services->userLua=vm.Get();
        services->syncPlayer=[](const auto&,const auto& s) { Report('S',s); };
        if (t.Board()) services->leaderboard=[](const auto& p,const auto&,const auto& s) {
            Check(p.mUnknown10==s.player);
            Report('B',s);
        };
        routes.BindScores(frames,services);
    }
    ~Native() {
        routes.UnbindWorld();
        Check(!frames.eliminated && !frames.victory && !frames.endManager);
        if (link->HasSession()) Check(link->Detach(manager.get()));
    }
    void Sync(bool repeat) { manager->SyncPlayerStats(repeat,*services); }
    void Submit() { link->SubmitScores(scores,*services); }
    void End() { link->EndMatch(*services); }
    void Notify() { frames.endManager(); }
    bool Close() { return manager->EndMatch(*services); }
    void Frame(bool eliminated,bool victory) {
        SimFrame f;
        f.mEliminatedStats=eliminated;
        f.mVictoryStats=victory;
        frames.Scores(f,scores);
    }
    void Snapshot() {
        auto* L=vm.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"calls");
        Show(manager->SessionState(),manager->CopyGame()->mUnknown1B5,
             manager->IsParticipant(),lua_tostring(L,-1));
        lua_pop(L,1);
    }
};
} // namespace gsmscores
int main(int argc,char** argv) { return gsmscores::Run<gsmscores::Native>(argc,argv); }
