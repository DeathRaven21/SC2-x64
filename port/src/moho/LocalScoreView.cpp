#include "LocalScoreView.h"
#include "DiskBdf.h"
#include "GamePauseMenu.h"
#include "GameSessionManager.h"
#include "InGameChat.h"
#include "Localization.h"
#include "LuaTransfer.h"
#include "SCGameSessionServices.h"
#include "Scoreboard.h"
#include "SessionLaunch.h"
#include "UIKeyMap.h"
#include "UISceneConsole.h"
#include "UIScenePath.h"
#include "UISceneScrollBar.h"
#include "UserFrameServices.h"
#include "UserResearch.h"
#include "VirtualFileSystem.h"
#include <stdexcept>
#include <utility>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
LuaObject Global(lua_State* L,const char* name) {
    Stack stack{L};
    lua_getglobal(L,name);
    return LuaObject(L,-1);
}
void Restore(lua_State* L,const char* name,const LuaObject& original) {
    if (!original.Push()) lua_pushnil(L);
    lua_setglobal(L,name);
}

// The local preview caches the most recent script publication before it
// creates a HUD. Keep that observer and forward the same 1-based values
// through the native UpdateUIScore binding for every subsequent beat.
int Publish(lua_State* L) {
    lua_settop(L,2);
    for (int index:{1,2}) {
        lua_pushvalue(L,lua_upvalueindex(index));
        lua_pushvalue(L,1);
        lua_pushvalue(L,2);
        lua_call(L,2,0);
    }
    return 0;
}

// Direct skirmishes have no lobby. Invert the SC team fields written by
// gsm::launch::TeamInfo. This read-only manager stays local to the view.
std::shared_ptr<GameSessionManager> LocalRoster(lua_State* L,const LaunchInfoNew& launch,int focus) {
    if (launch.mTeamInfo.empty()) return {};
    Stack stack{L};
    GSMGameData game;
    auto text=[L](const char* key) {
        lua_getfield(L,-1,key);
        const char* value=lua_tostring(L,-1);
        std::string result=value?value:"";
        lua_pop(L,1);
        return result;
    };
    auto integer=[L](const char* key,int fallback) {
        lua_getfield(L,-1,key);
        int value=lua_isnumber(L,-1)?int(lua_tointeger(L,-1)):fallback;
        lua_pop(L,1);
        return value;
    };
    auto flag=[L](const char* key) {
        lua_getfield(L,-1,key);
        bool value=lua_toboolean(L,-1)!=0;
        lua_pop(L,1);
        return value;
    };
    if (!launch.mScenarioInfo.empty()) {
        auto scenario=LuaDecode(launch.mScenarioInfo,L);
        if (scenario.Push() && lua_istable(L,-1)) {
            lua_getfield(L,-1,"Options");
            if (lua_istable(L,-1)) {
                auto victory=text("Victory");
                if (!victory.empty()) game.mVictory=std::move(victory);
            }
        }
        lua_settop(L,stack.top);
    }
    for (unsigned i=0;i<launch.mTeamInfo.size();++i) {
        auto team=LuaDecode(launch.mTeamInfo[i],L);
        if (!team.Push() || !lua_istable(L,-1)) return {};
        GSMPlayerData player;
        player.mUnknown10=i;
        player.mUnknown14=int(i);
        player.mUnknown28=static_cast<unsigned char>(i);
        player.mUnknown1C=integer("ArmyColor",0);
        player.mUnknown20=integer("PlayerColor",player.mUnknown1C);
        player.mUnknown29=static_cast<unsigned char>(unsigned(integer("Faction",1))-1);
        player.mUnknown24=int(unsigned(integer("Team",0))-1);
        player.mUnknown2A=flag("Human");
        player.mUnknown2C=flag("Civilian");
        player.mUnknown40=text("PlayerName");
        player.mUnknown5C=text("ArmyName");
        game.mPlayers.emplace(player.mUnknown28,player);
        lua_pop(L,1);
    }
    return GameSessionManager::Create(game,unsigned(focus));
}
} // namespace

struct LocalScoreView::Data {
    Services services;
    GamePauseHost& pause;
    BasicBDFLoadInterface bdf;
    SceneDisplay display;
    SceneRuntime runtime{bdf,display};
    SessionRestartData start;
    UserFrameServices frames;
    std::shared_ptr<SCGameSessionServices> session=std::make_shared<SCGameSessionServices>();
    ScoreboardHost host;
    Scoreboard board{host};
    InGameChatHost chatHost;
    InGameChat chat{chatHost};
    LuaObject oldUpdate,oldToggle;
    std::function<void(bool,bool,bool)> previousReturn;
    std::function<void()> previousHide;
    Element *hover=nullptr,*pressed=nullptr;
    bool bound=false;

    Data(GamePauseHost& owner,Services settings):services(std::move(settings)),pause(owner) {}
    ~Data() {
        if (!bound) return;
        if (board.active && services.hideWorld) services.hideWorld(false);
        pause.scoreboard=false;
        pause.hideScoreboard=std::move(previousHide);
        UIKeyMap::Get().onReturn=std::move(previousReturn);
        Restore(services.lua,"UpdateUIScore",oldUpdate);
        Restore(services.lua,"UIToggleScoreboard",oldToggle);
        chat.Shutdown();
        board.Shutdown();
    }

    bool Initialize() {
        auto* L=services.lua;
        start.manager=services.manager;
        if (!start.manager && services.launch)
            start.manager=LocalRoster(L,*services.launch,services.focusArmy());
        if (!start.manager || start.manager->IsCampaign()) return false;
        // The attached manager supplies the local roster only. Multiplayer
        // controls and transport callbacks remain inactive in a skirmish.
        frames.start=&start;
        frames.uiHidden=services.uiHidden && *services.uiHidden;
        session->frames=&frames;
        runtime.host.width=services.width;
        runtime.host.height=services.height;
        runtime.host.device=services.device;
        runtime.host.resolve=[](const char* name) {
            auto path=ScenePath(name);
            return DISK_GetFileSystem()->Resolve(path.c_str());
        };
        runtime.builtins.play=[this](const char* cue) {
            if (services.play) services.play(cue);
            return true;
        };
        runtime.builtins.execute=[](const char*) {};
        SceneScriptHost scripts;
        scripts.state=L;
        runtime.Initialize(scripts);
        host.Attach(runtime);
        host.session=session.get();
        host.armies=services.armies;
        host.focusArmy=services.focusArmy;
        host.play=services.play;
        host.lua=L;
        host.text=[this](const char* group,const char* key) {
            return LOC_Fallback(runtime.scripts.Text(key,group));
        };
        host.hideWorld=[this](bool hidden) {
            pause.scoreboard=board.active;
            if (services.hideWorld) services.hideWorld(hidden);
        };
        if (auto* painter=services.painter)
            host.measureText=[painter](const Element& item,const char* caption) {
                // Populate measures names before the first complete scene pass.
                if (!painter->Prepare(item)) throw std::runtime_error(painter->Error());
                return painter->Width(item.style.font,caption);
            };
        if (!board.Initialize()) return false;
        chatHost.Attach(runtime);
        chatHost.session=session;
        chatHost.lua=L;
        chatHost.play=services.play;
        chatHost.transitions.hide=[this](Scene&) {
            if (auto* edit=runtime.edits.Current()) runtime.edits.Release(*edit);
            Reset();
        };
        if (!chat.Initialize()) return false;
        if (auto* painter=services.painter) for (auto* panel:display.scenes) {
            if (!painter->PrepareLayers(*panel,L)) throw std::runtime_error(painter->Error());
        }

        Stack stack{L};
        oldUpdate=Global(L,"UpdateUIScore");
        oldToggle=Global(L,"UIToggleScoreboard");
        previousReturn=std::move(UIKeyMap::Get().onReturn);
        previousHide=std::move(pause.hideScoreboard);
        bound=true;
        pause.hideScoreboard=[this] { board.Close(); };
        board.Register(L);
        if (oldUpdate.Type()==LUA_TFUNCTION && oldUpdate.Push()) {
            lua_getglobal(L,"UpdateUIScore");
            lua_pushcclosure(L,Publish,2);
            lua_setglobal(L,"UpdateUIScore");
        }
        lua_getglobal(L,"playerSync");
        if (lua_istable(L,-1)) {
            lua_getfield(L,-1,"scores");
            if (lua_istable(L,-1)) for (unsigned i=0;i<board.order.size();++i) {
                lua_rawgeti(L,-1,int(i+1));
                if (lua_isnumber(L,-1)) board.SetScore(int(i),int(lua_tointeger(L,-1)));
                lua_pop(L,1);
            }
        }
        chat.Register(Console::Get());
        UIKeyMap::Get().onReturn=[this](bool shift,bool control,bool alt) {
            chat.Toggle(shift,control,alt);
        };
        return true;
    }

    void Reset() {
        if (pressed) pressed->buttonPressed=false;
        if (auto* item=runtime.host.capture) {
            item->buttonPressed=false;
            if (item->kind==Kind::Scroll) item->style.widget.Scroll().dragging=false;
        }
        runtime.host.capture=nullptr;
        hover=pressed=nullptr;
    }
    void Send(Element* item,const MauiEvent& event) {
        if (item) runtime.ticks.Dispatch(*item,event);
    }
};

// PC UIToggleScoreboard (0xc0ae10) checks the current manager before
// touching the scoreboard. Replays have no manager and campaigns stop at
// IsCampaign. Neither path owns chat or replaces the score publication.
struct LocalScoreView::Inactive {
    lua_State* L;
    LuaObject previous;
    ScoreboardHost host;
    Scoreboard board{host};

    Inactive(lua_State* state,std::shared_ptr<GameSessionManager> manager)
        :L(state),previous(Global(state,"UIToggleScoreboard")) {
        host.current=[manager=std::move(manager)] { return manager.get(); };
        board.RegisterToggle(L);
    }
    ~Inactive() { Restore(L,"UIToggleScoreboard",previous); }
};

LocalScoreView::LocalScoreView()=default;
LocalScoreView::~LocalScoreView()=default;

void LocalScoreView::Resize(int w,int h) {
    if (!data) return;
    data->services.width=w;
    data->services.height=h;
    data->runtime.Resize(w,h);
}

bool LocalScoreView::Bind(GamePauseHost& pause,Services services) {
    if (data || inactive || pause.campaign || pause.controller || pause.replay || pause.multiplayer ||
        !services.lua || !services.armies || !services.focusArmy ||
        services.width<=0 || services.height<=0 || Console::Get().Find("UIChatShow") ||
        Console::Get().Find("UIChatHide")) return false;
    auto next=std::make_unique<Data>(pause,std::move(services));
    if (!next->Initialize()) return false;
    data=std::move(next);
    return true;
}
bool LocalScoreView::BindInactive(lua_State* L,std::shared_ptr<GameSessionManager> manager) {
    if (data || inactive || !L || (manager && !manager->IsCampaign())) return false;
    inactive=std::make_unique<Inactive>(L,std::move(manager));
    return true;
}
const Scoreboard* LocalScoreView::Board() const { return data?&data->board:nullptr; }
bool LocalScoreView::Visible() const { return data && data->board.scene->visible; }
bool LocalScoreView::ChatActive() const { return data && data->chat.active; }
void LocalScoreView::CloseChat() { if (ChatActive()) data->chat.Activate(false); }

Element* LocalScoreView::Find(const char* name) const {
    if (ChatActive()) return data->chat.scene->Find(name);
    return Visible()?data->board.scene->Find(name):nullptr;
}
Element* LocalScoreView::Pick(int x,int y) const {
    if (ChatActive()) {
        if (auto* captured=data->runtime.host.capture) return captured;
        return data->chat.scene->Pick(x,y,false);
    }
    return Visible()?data->board.scene->Pick(x,y,false):nullptr;
}
void LocalScoreView::Character(int code,unsigned modifiers) {
    if (!ChatActive()) return;
    MauiEvent event;
    event.type=MET_Char;
    event.keyCode=code;
    event.modifiers=modifiers;
    data->Send(data->runtime.edits.Current(),event);
}
void LocalScoreView::Pointer(EMauiEventType type,int x,int y,int key,int wheel) {
    if (!data) return;
    auto& d=*data;
    auto* target=type==MET_MouseExit?nullptr:Pick(x,y);
    MauiEvent event;
    event.x=float(x);
    event.y=float(y);
    event.keyCode=key;
    event.wheelRotation=wheel;
    event.wheelDelta=120;
    if (target!=d.hover) {
        event.type=MET_MouseExit;
        d.Send(d.hover,event);
        event.type=MET_MouseEnter;
        d.hover=target;
        d.Send(target,event);
    }
    if (type==MET_MouseExit) return;
    if (type==MET_ButtonPress || type==MET_ButtonDClick) d.pressed=target;
    if (type==MET_ButtonRelease) {
        if (!d.runtime.host.capture && d.pressed!=target) target=nullptr;
        if (d.pressed && d.pressed!=target) d.pressed->buttonPressed=false;
        d.pressed=nullptr;
    }
    event.type=type;
    d.Send(target,event);
}
void LocalScoreView::CancelPointer() {
    if (!data) return;
    Pointer(MET_MouseExit,-1,-1);
    data->Reset();
}
void LocalScoreView::Update(float elapsed) {
    if (!data) return;
    auto& d=*data;
    bool hidden=d.services.uiHidden && *d.services.uiHidden;
    if (d.frames.uiHidden!=hidden) {
        d.frames.uiHidden=hidden;
        if (d.board.active) d.board.Activate(true);
    }
    d.board.Update(elapsed);
    d.chat.Update(elapsed);
    if (Visible() || d.chat.scene->visible) d.runtime.ticks.Update(elapsed,&d.runtime.stack);
}
bool LocalScoreView::Draw(PrimBatcher& batch,const ScenePainter::State& view) {
    if (!data || (!Visible() && !data->chat.scene->visible)) return true;
    auto state=view;
    state.hover=data->hover;
    state.pressed=data->pressed;
    return data->services.painter && data->services.painter->Draw(batch,data->display,0,state);
}
} // namespace Moho::ui
