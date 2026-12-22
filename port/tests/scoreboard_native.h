#pragma once
#include "scoreboard_fixture.h"
#include "Scoreboard.h"
#include "GameSessionManager.h"
#include "MauiEvent.h"
#include "SCGameSessionServices.h"
#include "ScriptState.h"
#include "SessionLaunch.h"
#include "UserFrameServices.h"
#include "UserResearch.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace scoreboard {
using namespace Moho;
struct Native {
    ScriptState vm;
    LuaInitGroups groups;
    ui::Scene scene;
    ui::Element nodes[Count],fallback;
    ui::SceneActions actions;
    UserArmy armies[11];
    UserArmyContext context{0};
    UserFrameServices frames;
    SessionRestartData start;
    SCGameSessionServices session;
    WorldSelection selection;
    bool navigation=false;
    std::function<void(unsigned)> speaker;
    ui::ScoreboardHost host;
    std::unique_ptr<ui::Scoreboard> board;
    Native() {
        host.actions=&actions;
        host.armies=&context;
        host.focusArmy=[] {return trial.Focus();};
        host.selection=&selection;
        host.session=&session;
        host.navigation=&navigation;
        host.defaultFocus=&fallback;
        host.transitions.show=[](auto&) { std::printf(" show"); };
        host.transitions.hide=[](auto&) { std::printf(" hide"); };
        host.load=[this](const char* alias,const char* name) { Loaded(alias,name);return &scene; };
        host.remove=Removed;
        host.text=TextLookup;
        host.play=Playing;
        host.hideWorld=WorldHidden;
        host.start=Start;
        host.speaking=[this](auto cb) { speaker=std::move(cb);Listening(bool(speaker)); };
        host.focus=[this](auto* p) { Check(p==&fallback || p==nodes+Bg);Focus(p==nodes+Bg); };
        frames.start=&start;
        Check(!vm.Run(skirmishflags::script,"@palette"));
        Check(!vm.Run("function LOC(v) return 'Translated '..v end","@loc"));
        host.lua=vm.Get();
        host.reader=[](lua_State* L,const char* path,const LuaReference* env) {
            Check(!std::strcmp(path,"/lua/common/GameColors.lua") && env->Push());
            lua_getglobal(L,"palette");
            lua_getfield(L,-1,"GameColors");
            lua_setfield(L,-3,"GameColors");
            lua_pop(L,2);
            return true;
        };
    }
    void Begin() {
        navigation=false;
        scene=ui::Scene{};
        scene.visible=trial.Visible();
        scene.active=trial.Active();
        for (U k=0;k<Count;++k) {
            auto& n=nodes[k];
            n=ui::Element{};
            n.name=Key(k);
            n.visible=trial.Shown(k);
            n.style.fill=0;
            if (trial.Has(k)) scene.AddLayer(n);
        }
        nodes[Bg].rect={20,30,300,trial.Bottom()};
        context.armies.clear();
        for (U j=0;j<trial.Armies();++j) {
            auto& a=armies[j];
            a.mConstant.mIndex=j;
            a.mConstant.mCivilian=trial.Civilian(j);
            a.mConstant.mPlayerName=trial.Player(j);
            a.mVariable.mFaction=trial.Race(j);
            context.armies.push_back(&a);
        }
        GSMGameData data;
        data.mUnknownDD=trial.Campaign();
        data.mVictory=trial.Victory();
        for (U j=0;j<trial.Rows();++j) {
            auto& p=data.mPlayers.emplace(j,GSMPlayerData{})->second;
            p.mUnknown10=trial.PlayerId(j);
            p.mUnknown14=int(j);
            p.mUnknown1C=trial.Color(j);
            p.mUnknown24=trial.TeamId(j);
            p.mUnknown28=j;
            p.mUnknown29=trial.Race(j);
            p.mUnknown2A=trial.Human(j);
            p.mUnknown2B=trial.Observer(j);
        }
        start.manager=GameSessionManager::Create(data,0);
        start.restrictSpeed=trial.Multi();
        session.frames=trial.World()?&frames:nullptr;
        frames.uiHidden=trial.Hidden();
        host.controller=trial.Pad();
        board=std::make_unique<ui::Scoreboard>(host);
        Check(!board->scene && !board->active && board->timers.empty() && board->order.empty());
        for (auto& row:board->rows)
            Check(row.army==-1 && !row.name && !row.team && !row.score && !row.group && !row.sim);
        Check(board->Initialize()==trial.Loads());
        Check(actions.Size()==(trial.Loads()?(trial.Pad()?2u:3u):0u));
        Check(bool(board->scene)==trial.Loads());
        if (trial.type!=Init) {
            board->Register(groups);
            board->Register(groups);
            auto* entry=groups.user.First();
            for (int j=1;j>=0;--j) {
                Check(entry);
                Form(entry->Name(),entry->Category(),entry->Help(),j);
                entry=entry->Next();
            }
            Check(!entry);
            if (trial.i&4) board->Register(vm.Get()); else groups.user.Apply(vm.Get());
        }
    }
    void Script(const char* code) { Check(!vm.Run(code,"@scoreboard")); }
    void Close() { board->Close(); }
    void Dispatch(U id,Event e,U source=Bg) {
        MauiEvent event;
        event.type=EMauiEventType(e.type);
        event.keyCode=e.key;
        event.axis=EMauiJoystickAxis(e.axis);
        event.joystickX=e.x;
        event.joystickY=e.y;
        event.button=EMauiJoystickButton(e.button);
        bool result=actions.Dispatch(nodes[source],event,scoreboard::actions[id],"scoreboard event argument");
        std::printf(" a%u.%d",id,result);
    }
    void Snapshot() {
        Check(board->scene==&scene);
        std::printf(" n%d",navigation);
        State(board->active,board->multiplayer,scene.visible,nodes[Bg].rect.y1,U(board->order.size()),board->selected);
        Check(board->order.size()==trial.Rows());
        for (auto* p:board->order)
            Player(p->player,p->name.c_str(),p->score,p->flag.c_str(),p->faction.c_str(),p->muted,p->army,p->team,p->mic);
        for (U j=0;j<trial.Rows();++j) {
            auto& r=board->rows[j];
            auto* n=nodes+j*Stride;
            Check(r.group==n+Group && r.team==n+Team && r.name==n+Name && r.score==n+Score &&
                  r.mic==n+Mic && r.micMuted==n+Muted && r.teamColor==n+TeamColor &&
                  r.ping==n+Ping && r.sim==n+Sim && r.faction==n+Faction);
            Check(r.background==(trial.Pad()?n+Background:nullptr));
            auto* p=board->Player(int(j));
            if (trial.type==Init) Check(p==board->order[j]);
            int index=-1;
            for (U k=0;k<trial.Rows();++k) if (r.player==board->order[k]) index=int(k);
            std::printf(" r%d,%d",r.army,index);
        }
        std::printf(" e");
        for (U k=0;k<Count;++k) {
            auto& n=nodes[k];
            U fill;
            std::memcpy(&fill,&n.style.fill,4);
            Item(k,n.visible,n.style.text,n.style.textures[0],fill);
        }
    }
    void Finish() {
        board->Shutdown();
        Check(!board->scene && board->order.empty() && !actions.Size());
        board.reset();
        Check(!lua_gettop(vm.Get()) && !groups.user.First());
    }
};
} // namespace scoreboard
