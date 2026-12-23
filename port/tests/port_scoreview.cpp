#include "stock_frontend_native.h"
#include "stock_world_input.h"
#include "GamePauseMenu.h"
#include "GameSessionManager.h"
#include "LocalScoreView.h"
#include "MauiFrameInput.h"
#include "MauiKeyCode.h"
#include "Scoreboard.h"
#include "UISceneScrollBar.h"
#include <cmath>

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Match : stockfrontend::Context {
    stockworld::ConsoleView commands;
    UserArmyContext players{0};
    UserArmy armies[3];
    LaunchInfoNew launch;
    std::shared_ptr<GameSessionManager> manager;
    LuaInitGroups groups;
    ui::GamePauseHost pause{ui};
    ui::GamePauseMenu menu{pause};
    ui::GamePauseBinding pauseKey{groups,&menu};
    UIKeyMap& keys=UIKeyMap::Get();
    bool hidden=false,gestures=false,paused=false;
    unsigned restores=0;
    std::vector<std::string> cues;

    explicit Match(bool title) {
        ui.host.width=title?1600:1280;
        ui.host.height=title?900:720;
        ui.ticks.clock=[] {return 1.;};
        commands.current.lua=L;
        Console::Get().Register(L);
        keys.Register(L);
        groups.user.Apply(L);
        Script("function DebugFacilitiesEnabled() return false end function SessionIsActive() return true end");
        Script(stockworld::ui);
        EnsureUserProfile(L,"Player");
        keys.Clear();
        Require(keys.Initialize(L) && keys.Parse("F2")==0x71 && keys.Parse("F10")==0x79,"stock PC function keys");
        keys.onReturn=[this](bool,bool,bool) { ++restores; };
        pause.hasSession=true;
        pause.pause=[this] { paused=true; };
        pause.resume=[this] { paused=false; };
        Require(menu.Initialize(),"stock pause scene");

        GSMGameData game;
        game.mVictory=title?"domination":"demoralization";
        Script("scenario={Options={Victory='demoralization'}}");
        launch.mScenarioInfo=Encode("scenario");
        for (unsigned i=0;i<3;++i) {
            auto& p=game.mPlayers.emplace(i,GSMPlayerData{})->second;
            p.mUnknown10=i+10;
            p.mUnknown14=int(i);
            p.mUnknown1C=int(i);
            p.mUnknown24=i==2?2:1;
            p.mUnknown28=i;
            p.mUnknown29=i;
            p.mUnknown2A=i==0;
            p.mUnknown40=i==0?"Pilot":i==1?"Machine":"Scout";
            auto& army=armies[i];
            army.mConstant.mIndex=i;
            army.mConstant.mPlayerName=p.mUnknown40;
            army.mVariable.mFaction=int(i);
            players.armies.push_back(&army);
            std::string seat="seat={ArmyName='ARMY_"+std::to_string(i+1)+"',PlayerName='"+p.mUnknown40+
                "',Faction="+std::to_string(i+1)+",Team="+std::to_string(p.mUnknown24+1)+
                ",ArmyColor="+std::to_string(i)+",Human="+(i?"false":"true")+"}";
            Script(seat.c_str());
            launch.mTeamInfo.push_back(Encode("seat"));
        }
        if (title) {
            auto& observer=game.mPlayers.emplace(3,GSMPlayerData{})->second;
            observer.mUnknown2B=true;
            observer.mUnknown40="Spectator";
            manager=GameSessionManager::Create(game,10);
        }
        Script(R"lua(
savedScore=UpdateUIScore
assert(UIToggleScoreboard==nil)
local simSync=setmetatable({},{__index=_G})
doscript('/lua/SimSync.lua',simSync)
function PublishScores(rows)
    simSync.ResetSyncTable()
    PreviousSync=Sync
    Sync=simSync.Sync
    Sync.Score=rows
    OnSync()
end
PublishScores({{score=30},{score=100},{score=50}})
assert(playerSync.scores[2]==100)
)lua");
    }
    ~Match() {
        keys.Clear();
        keys.onReturn={};
    }
    std::string Encode(const char* name) {
        lua_getglobal(L,name);
        auto result=LuaEncode(LuaObject(L,-1));
        lua_pop(L,1);
        return result;
    }
    ui::LocalScoreView::Services Services() {
        ui::LocalScoreView::Services s;
        s.lua=L;
        s.armies=&players;
        s.focusArmy=[] { return 0; };
        s.manager=manager;
        s.launch=&launch;
        s.width=ui.host.width;
        s.height=ui.host.height;
        s.uiHidden=&hidden;
        s.play=[this](const char* path) { cues.emplace_back(path); };
        s.hideWorld=[this](bool state) { gestures=state; };
        return s;
    }
    void Key(int code,bool repeat=false) {
        MauiKeyEvent key{MET_Char,KeycodeMSWToMaui(code),code,false,false,false};
        keys.HandleKey(key,repeat?0x40000000:0);
        Require(!lua_gettop(L),"key mapping stack");
    }
    void Click(ui::LocalScoreView& view,const char* name) {
        auto* item=view.Find(name);
        Require(item && item->visible && item->enabled,"active chat control");
        int x=(item->rect.x0+item->rect.x1)/2,y=(item->rect.y0+item->rect.y1)/2;
        Require(view.Pick(x,y)==item,"chat picking");
        view.Pointer(MET_ButtonPress,x,y,1);
        view.Pointer(MET_ButtonRelease,x,y,1);
    }
    void CheckRow(const ui::Scoreboard& board,unsigned index,int army,float fill) {
        auto& row=board.rows[index];
        Require(row.player && row.player==board.Player(army) && row.army==army,"sorted player reference");
        if (row.name->style.text!=armies[army].mConstant.mPlayerName)
            throw std::runtime_error("row name "+row.name->style.text+" for army "+std::to_string(army));
        Require(row.team->style.text==(army==2?"2":"1") && !row.player->flag.empty(),"team and flag");
        Require(std::abs(row.score->style.fill-fill)<.0001f,"score proportion");
        bool highlight=row.score->style.textures[0].find("status_score_player.dds")!=std::string::npos;
        Require(highlight==(army==0),"local army highlight follows sorting");
        Require(!row.mic->visible,"offline microphone remained visible after recursive group show");
        Require(!row.micMuted->visible && !row.ping->visible && !row.sim->visible,"no offline connection icons");
    }
    void Chat(ui::LocalScoreView& view) {
        Key(13);
        Require(!view.ChatActive() && !restores,"Return chat remains gated offline");
        Console::Get().Execute("UIChatShow");
        Require(view.ChatActive(),"stock explicit chat action");
        auto* history=view.Find("label_chat_area");
        for (char c:std::string("hello")) view.Character(c);
        view.Character(13);
        Require(history && history->style.text=="[Pilot] hello","local chat append");
        Click(view,"cb_chat_team");
        for (char c:std::string("ready")) view.Character(c);
        Click(view,"send_btn");
        Require(history->style.text.find("[TEAM: Pilot] ready")!=std::string::npos,"team chat append");
        view.Character(13);
        Require(!view.ChatActive(),"empty edit closes chat");
        Console::Get().Execute("UIChatShow");
        Click(view,"x_button");
        Require(!view.ChatActive(),"close chat button");
        Console::Get().Execute("UIChatShow");
        Console::Get().Execute("UIChatHide");
        Require(!view.ChatActive(),"stock chat hide");
    }
    void CheckInactive(bool campaign) {
        auto* previous=ui::SceneRuntime::Current();
        std::shared_ptr<GameSessionManager> current;
        if (campaign) {
            GSMGameData game;
            game.mUnknownDD=true;
            current=GameSessionManager::Create(game,0);
            Require(current && current->IsCampaign(),"campaign manager");
            Script("function UIToggleScoreboard() return 'prior' end");
        }
        Script("priorToggle=UIToggleScoreboard");
        {
            ui::LocalScoreView view;
            Require(!view.BindInactive(nullptr,current),"missing VM");
            if (manager) Require(!view.BindInactive(L,manager),"active skirmish needs the full scoreboard");
            Require(view.BindInactive(L,current) && !view.BindInactive(L,current) &&
                    !view.Bind(pause,Services()),"exclusive inactive owner");
            Script(R"lua(
assert(type(UIToggleScoreboard)=='function' and UIToggleScoreboard~=priorToggle)
assert(UpdateUIScore==savedScore)
local toggle=UIToggleScoreboard
toggles=0
function UIToggleScoreboard()
    assert(select('#',toggle())==0)
    toggles=toggles+1
end
)lua");
            Key(0x71);
            Key(0x71,true);
            Script("assert(toggles==1 and UpdateUIScore==savedScore)");
            view.Update(.1f);
            Require(!view.Board() && !view.Visible() && !view.ChatActive() && !pause.scoreboard &&
                    !pause.hideScoreboard && !Console::Get().Find("UIChatShow") && !gestures &&
                    !paused && cues.empty() && !menu.Requested(),"F2 leaves campaign and replay unchanged");
        }
        Script("assert(UIToggleScoreboard==priorToggle and UpdateUIScore==savedScore) UIToggleScoreboard=nil");
        Require(ui::SceneRuntime::Current()==previous && !lua_gettop(L),"inactive F2 cleanup");
    }
    void Run() {
        CheckInactive(false);
        CheckInactive(true);
        auto* previous=ui::SceneRuntime::Current();
        {
            ui::LocalScoreView view;
            pause.campaign=true;
            Require(!view.Bind(pause,Services()),"no campaign scoreboard");
            pause.campaign=false;
            pause.replay=true;
            Require(!view.Bind(pause,Services()),"replay retains separate input owner");
            pause.replay=false;
            Require(view.Bind(pause,Services()),"PC view binding");
            Require(!view.BindInactive(L,nullptr),"active owner rejects replacement");
            auto& board=*view.Board();
            Require(board.scene && board.order.size()==8 && !view.Visible(),"hidden stock eight-row PC board");
            Require(board.Player(1)->score==100 && board.Player(2)->score==50,"seed from early publication");
            Key(0x71);
            Require(view.Visible() && pause.scoreboard && gestures && !paused,"F2 nonpausing view");
            Require(cues.size()==1 && cues.back().find("Score_window_open")!=std::string::npos,"open cue");
            Require(!board.multiplayer && !view.Find("label_ping")->visible && !view.Find("label_sim")->visible &&
                    !view.Find("g_challenge")->visible && !view.Find("g_player4")->visible,"offline row count");
            Require(view.Find("label_scoreboard")->style.text==(manager?"Supremacy":"Assassination"),
                    "victory condition localization");
            CheckRow(board,0,1,1.f);
            CheckRow(board,1,2,.5f);
            CheckRow(board,2,0,.3f);
            std::printf("scoreview %s %dx%d title=%s initial=%s,%s,%s\n",manager?"retained":"direct",
                        ui.host.width,ui.host.height,view.Find("label_scoreboard")->style.text.c_str(),
                        board.rows[0].name->style.text.c_str(),board.rows[1].name->style.text.c_str(),
                        board.rows[2].name->style.text.c_str());
            Key(0x71,true);
            Require(view.Visible() && cues.size()==1,"no repeat toggles");
            Script(R"lua(
PublishScores({{score=200},{score=100},{score=10}})
assert(playerSync.scores[1]==200 and playerSync.scores[3]==10)
UpdateUIScore(0,999) UpdateUIScore(9,900)
)lua");
            CheckRow(board,0,0,1.f);
            CheckRow(board,1,1,.5f);
            CheckRow(board,2,2,.05f);
            armies[1].mVariable.mUnknown160=true;
            view.Update(.5f);
            Require(board.Player(1)->faction.find("faction_cybran.dds")!=std::string::npos,"status threshold");
            view.Update(.01f);
            Require(board.Player(1)->faction.find("mic_muted.dds")!=std::string::npos,"defeated army status");
            Key(0x71);
            Require(!view.Visible() && !gestures && !pause.scoreboard && !paused &&
                    cues.back().find("Score_window_close")!=std::string::npos,"F2 close cue");
            Script("PublishScores({[3]={score=400}})");
            Key(0x71);
            CheckRow(board,0,2,1.f);
            CheckRow(board,1,0,.5f);
            CheckRow(board,2,1,.25f);
            hidden=true;
            view.Update(.1f);
            Require(!view.Visible() && !gestures,"hidden HUD");
            hidden=false;
            view.Update(.1f);
            Require(view.Visible() && gestures,"HUD restored");
            Key(0x79);
            Require(menu.Requested() && paused && !view.Visible() && !gestures,"F10 closes score and pauses");
            Key(0x79);
            Require(!menu.Requested() && !paused && !view.Visible(),"F10 resumes");
            Chat(view);
            Require(!lua_gettop(L),"scoreview stack balance");
        }
        Require(ui::SceneRuntime::Current()==previous && !pause.scoreboard && !pause.hideScoreboard &&
                !Console::Get().Find("UIChatShow") && !Console::Get().Find("UIChatHide"),"restore PC hosts");
        Key(13);
        Require(restores==1,"restore Return handler");
        Script("assert(UIToggleScoreboard==nil and UpdateUIScore==savedScore) UpdateUIScore(1,41) assert(playerSync.scores[1]==41)");
    }
};
} // namespace

int main() {
    try {
        std::setvbuf(stdout,nullptr,_IONBF,0);
        Mount mount;
        for (bool retained:{false,true}) {
            Match match(retained);
            match.Run();
        }
        std::puts("scoreview passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"scoreview %s\n",e.what());
        return 1;
    }
}
