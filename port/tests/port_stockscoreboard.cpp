#include "stock_frontend_native.h"
#include "Scoreboard.h"
#include "GameSessionManager.h"
#include "SCGameSessionServices.h"
#include "UserFrameServices.h"
#include "UserResearch.h"

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* path:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(path,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Test : stockfrontend::Context {
    SessionRestartData start;
    UserFrameServices frames;
    SCGameSessionServices session;
    UserArmyContext context{0};
    UserArmy armies[3];
    ui::ScoreboardHost host;
    std::function<void(unsigned)> speak;
    unsigned bets=0,starts=0;
    bool hidden=false,muted=false;
    ui::Scoreboard board{host};
    Test() {
        ui.ticks.clock=[] { return 1.; };
        host.Attach(ui);
        host.lua=L;
        host.session=&session;
        session.frames=&frames;
        frames.start=&start;
        start.restrictSpeed=true;
        frames.betsEnabled=true;
        GSMGameData game;
        game.mVictory="demoralization";
        for (unsigned i=0;i<3;++i) {
            auto& p=game.mPlayers.emplace(i,GSMPlayerData{})->second;
            p.mUnknown10=17+i;
            p.mUnknown14=int(i);
            p.mUnknown28=i;
            p.mUnknown29=i;
            p.mUnknown2A=i!=2;
            p.mUnknown24=int(i+1);
            p.mUnknown1C=int(i);
            auto& army=armies[i];
            army.mConstant.mIndex=i;
            army.mConstant.mPlayerName="Player "+std::to_string(i+1);
            army.mVariable.mFaction=i;
            context.armies.push_back(&army);
        }
        start.manager=GameSessionManager::Create(game,17);
        host.armies=&context;
        host.focusArmy=[] {return 0;};
        host.speaking=[this](auto handler) { speak=std::move(handler); };
        host.hasVoice=[](unsigned id) { return id==18; };
        host.muted=[this](unsigned) { return muted; };
        host.setMuted=[this](unsigned id,bool value) {
            Require(id==18,"mute target");
            muted=value;
        };
        host.hideWorld=[this](bool value) { hidden=value; };
        host.requestBet=[this] { ++bets; };
        host.start=[this] { ++starts; };
        host.connectionStats=[](unsigned player,float& ping,int& speed) {
            ping=float(player+20);speed=-1;return true;
        };
        board.Register(L);
    }
    ui::Element& Control(const char* name) {
        auto* item=board.scene->Find(name);
        if (!item) throw std::runtime_error(std::string("missing control ")+name);
        return *item;
    }
    void Click(ui::Element& item) {
        MauiEvent e;
        e.x=float(item.rect.x0+item.rect.x1)*.5f;
        e.y=float(item.rect.y0+item.rect.y1)*.5f;
        e.keyCode=1;
        e.type=MET_ButtonPress;
        auto* target=ui::PickSceneControl(display.scenes,int(e.x),int(e.y),true);
        if (target!=&item)
            throw std::runtime_error("scoreboard picking "+item.name+" got "+(target?target->name:"none"));
        ui.ticks.Dispatch(item,e);
        e.type=MET_ButtonRelease;
        ui.ticks.Dispatch(item,e);
    }
    void Run(bool controller) {
        host.controller=controller;
        ui.host.resolve=[controller](const char* name) {
            auto key=ui::ScenePath(name,ui::SceneWindowSuffix().c_str(),controller,1280,720,
                [](const char* path) { return !DISK_GetFileSystem()->Resolve(path).empty(); });
            return DISK_GetFileSystem()->Resolve(key.c_str());
        };
        auto actions=ui.actions.Size();
        Require(board.Initialize() && !board.scene->visible,"scoreboard init");
        std::printf("controller %d, %u rows\n",controller,unsigned(board.order.size()));
        Require(board.order.size()==(controller?4u:8u),"scoreboard slots");
        Script("UIToggleScoreboard() UpdateUIScore(1,60) UpdateUIScore(2,120) UpdateUIScore(3,0)");
        Require(board.active && board.scene->visible && hidden && speak,"open");
        auto& first=board.rows[0];
        auto& second=board.rows[1];
        Require(first.player==board.Player(1) && second.player==board.Player(0),"score ordering");
        Require(first.name->style.text=="Player 2" && second.name->style.text=="Player 1","sorted names");
        Require(first.score->style.fill==1.f && second.score->style.fill==.5f,"score fills");
        Require(first.team->style.text=="2" && !first.player->flag.empty(),"team and faction flag");
        auto previous=speak;
        if (controller) {
            MauiEvent e;
            e.type=MET_JoystickAnalogMotion;
            e.axis=EMJA_LeftThumbstick;
            e.joystickY=-18000;
            auto& bg=Control("bg");
            ui.ticks.Dispatch(bg,e);
            Require(board.selected==1,"scoreboard down");
            e.type=MET_JoystickButtonRelease;
            e.button=EMJB_Start;
            ui.ticks.Dispatch(bg,e);
            Require(starts==1,"pause");
            e.button=EMJB_Back;
            ui.ticks.Dispatch(bg,e);
        } else {
            board.Update(.75f);
            Require(first.ping && first.ping->style.text=="38" && first.sim && first.sim->style.text=="-1",
                    "connection details");
            speak(18);
            Require(first.mic && first.mic->visible && first.player->mic,"speaking icon");
            Click(*first.mic);
            Require(muted && first.micMuted && first.micMuted->visible,"mute icon");
            Click(Control("b_challenge"));
            Require(bets==1,"challenge");
            Script("UIToggleScoreboard()");
        }
        Require(!board.active && !board.scene->visible && !hidden && !speak,"close");
        board.Shutdown();
        previous(18);
        Require(!board.scene && ui.actions.Size()==actions,"teardown");
        Require(!lua_gettop(L),"Lua balance");
    }
};
} // namespace
int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount files;
        Test test;
        test.Run(false);
        test.Run(true);
        std::puts("stockscoreboard passed");
        return 0;
    } catch (const std::exception& problem) {
        std::fprintf(stderr,"stockscoreboard: %s\n",problem.what());
        return 1;
    }
}
