#include "ClientManager.h"
#include "GameRules.h"
#include "LaunchInfo.h"
#include "LuaTransfer.h"
#include "ScriptState.h"
#include "SessionPhase.h"
#include "SessionSave.h"
#include "UISceneDisplay.h"
#include "UserFrame.h"
#include "UserFrameServices.h"
#include "UserWorldInput.h"
#include "WorldParticles.h"
#include "userframesync_fixture.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace userframesync {
using namespace Moho;
static bool active=false;
static void Update() { if (active) Mark('U'); }
struct Particles final : IWorldParticles {
    void SkipFrame() override { Mark('S'); }
    void AddAll(const WorldParticleList&) override { Mark('A'); }
    void Clear() override { std::abort(); }
    void AddBeam(const SWorldBeam&) override { std::abort(); }
    void AddParticle(const SWorldParticle&,ParticleHandle*) override { std::abort(); }
    void AddTrail(const WorldTrail&,TrailHandle*) override { std::abort(); }
    void Draw(const draw::Camera&,bool,int,float) override { std::abort(); }
    bool HasRefraction() const override { std::abort(); }
    void ClearRefraction() override { std::abort(); }
    void DrawRefraction(const draw::Camera&,int,float,ID3DRenderTarget*) override { std::abort(); }
};
struct Native : Listener<const UserSelectionChange&> {
    CClientManagerImpl manager{0,0,false};
    CMarshaller sink{manager};
    CSimDriver driver{sink};
    UserCommandDB db{0};
    ScriptState vm;
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserUnit widget;
    WorldOrderServices services;
    UserWorldView world{orders};
    UserWorldInput input{world,services,widget};
    struct Rules final : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        void UpdateState(lua_State*) override { std::abort(); }
    } rules;
    SessionPhase phase;
    Particles particles;
    std::vector<LaunchCommandSource> sources;
    std::shared_ptr<bool> refresh=std::make_shared<bool>(false);
    UserFrameServices host;
    std::unique_ptr<UserFrameReceiver> frames;
    void OnEvent(const UserSelectionChange& event) override {
        Check(event.current.empty());
        Mark('F');
    }
    explicit Native(Case q) {
        Check(!vm.Run(init,"@init"));
        view.lua=vm.Get();
        view.army=~0u;
        orders.rules=&rules;
        // StopRecording wakes the command worker. The other frame operations
        // in this fixture only change player state.
        driver.mSignal=[] { Mark('d'); };
        orders.refresh=refresh;
        orders.selectionChanged.Subscribe(*this);
        phase.phase=int(q.OriginalPhase());
        phase.canRestart=q.CanRestart();
        for (U i=0;i<4;++i)
            sources.push_back({i,i==2?"the second long source":"src"+std::to_string(i),0});
        if (q.index&1) {
            LaunchInfoLoad loaded;
            loaded.mUnknown98=true;
            auto saved=std::make_shared<SSessionSaveData>();
            saved->mSelectionSets.emplace(42,"missing unit");
            loaded.mUnknownA0=saved;
            host.Prepare(loaded);
            Check(host.betsEnabled && host.selections.get()==&saved->mSelectionSets);
            Check(!vm.Run(R"(
function import(path)
    return {ResetSelectionSets=function(t) assert(next(t)==nil) end}
end
)","@groups"));
        }
        host.sources=&sources;
        host.particles=&particles;
        host.phase=&phase;
        host.exitOnGameOver=q.Exit();
        host.restartOnGameOver=q.Restart();
        if (q.HasManager()) {
            if (q.CanFinish()) host.endManager=[] { Mark('m'); };
            host.requestStart=[](const auto& r) { Request('R',r.state,r.source,r.rounds,r.target); };
            host.requestEnd=[](const auto& r) { Request('T',r.state,r.source,r.rounds,r.target); };
        }
        host.gameOver=[] { Mark('G'); };
        host.exitApplication=[] { Mark('X'); };
        host.message=[](const char* value) { std::printf("M%s ",value); };
        host.desync=[](int tick,const auto& names) {
            std::printf("D%d/",tick);
            for (const auto& text:names) std::printf("%s/",text.c_str());
        };
        if (q.HasController()) host.controllerBeat=[] { Mark('B'); };
        host.eliminated=[](ArmyScoreTable) { Mark('L'); };
        host.victory=[](ArmyScoreTable) { Mark('V'); };
        frames=std::make_unique<UserFrameReceiver>(orders,128,128);
        frames->services=&host;
    }
    void Apply(Case q) {
        auto* L=vm.Get();
        Check(!vm.Run(q.Chunk(),"@out"));
        SimFrame frame;
        lua_getglobal(L,"out");
        frame.mSync=LuaEncode(LuaObject(L,-1));
        lua_pop(L,1);
        frame.mBeat=q.Beat();frame.mTick=q.Tick();frame.mFocusArmy=q.Focus();
        frame.mTickComplete=q.Complete();frame.mPausedBy=q.Paused()?1:-1;
        frame.mStopped=q.Stopped();frame.mFogOfWar=q.Fog();
        frame.mArmyStatsSyncRequested=q.step==4;
        frame.mEliminatedStats=q.Elimination();frame.mVictoryStats=q.Victory();
        frame.mRequestState=q.State();frame.mRequestSource=q.Source();
        frame.mRounds=q.Rounds();frame.mRequestTarget=q.Target();frame.mBetsEnabled=q.Bets();
        if (q.Particles()) frame.mWorldParticles=std::make_shared<WorldParticleList>();
        if (q.Message()) frame.mMessages.emplace_back(q.Text());
        for (U i=0;i<q.Losses();++i) frame.mDiscrepancies.emplace_back().sender=q.LostSource(i);
        *refresh=false;
        frames->Apply(frame);
        Check(*refresh && !host.selections);
        auto& r=host.request;
        Request('=',r.state,r.source,r.rounds,r.target);
        std::printf("%d/%u/%u/%u/%u/%u/%u/%u/%u/%u ",frames->tick,U(frames->tickComplete),
                    frames->FocusArmy(),frames->localArmy,U(frames->stopped),U(host.betsEnabled),
                    U(input.pad.firstBlock),U(frames->fogOfWar),U(phase.phase),U(lua_gettop(L)));
        if (lua_gettop(L)) lua_pop(L,1);
        lua_getglobal(L,"seen");
        float seen=float(lua_tonumber(L,-1));
        U bits;
        std::memcpy(&bits,&seen,sizeof(bits));
        std::printf("%u",bits);
        lua_pop(L,1);
    }
};
} // namespace userframesync
int main(int argc,char** argv) {
    auto& display=Moho::ui::SceneDisplay::Get();
    display.RegisterUpdate(userframesync::Update);
    display.NotifyUpdate();
    userframesync::active=true;
    int result=userframesync::Run<userframesync::Native>(argc,argv);
    display.UnregisterUpdate(userframesync::Update);
    return result;
}
