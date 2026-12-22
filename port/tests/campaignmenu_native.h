#pragma once
#include "campaignmenu_fixture.h"
#include "../src/moho/CampaignMenu.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
extern "C" {
#include <lua.h>
}

namespace campaignmenu {
using namespace Moho;
inline void Panel(ui::Scene& scene,const std::vector<std::string>& names) {
    uiscene::Packed p;
    p.Space(152);
    Put(p.raw,0,1280);Put(p.raw,4,720);
    const U n=U(names.size());
    const U table=p.Space(108*n);
    Put(p.raw,16,n);
    p.Link(20,table);
    for (U i=0;i<n;++i) {
        const U pos=table+108*i;
        p.Link(pos+16,p.Space(28));
        p.String(pos+20,names[i]);
        p.String(pos+24,"");
        Put(p.raw,pos+28,i+1);
        Put(p.raw,pos+32,1);
        Put(p.raw,pos+104,i);
    }
    uiscene::Memory io;
    io.data=names.empty()?uiscene::Generate(0):p.Finish();
    File f(io);
    std::int64_t start=0;
    U bytes=0;
    Check(!f.Load("fixture",start,bytes) && scene.Load(f));
}
struct Native {
    ScriptState vm;
    CampaignHost host;
    CampaignMenu state{CommandLine(0,nullptr),host};
    ui::Scene screens[2];
    Case trial{};
    int wheel=0;
    Native() {
        host.lua=vm.Get();
        host.load=[&](const char* name,const char* file) {
            Load(name,file);
            return &screens[std::strcmp(name,"campaign_menu")?1:0];
        };
        host.remove=Remove;
        host.bind=[](const char* name,CampaignAction action) { Add(name,U(action)); };
        host.unbind=Drop;
        host.configureWheel=[&](ui::Element& e,int n) {
            Check(e.name=="rs_menu_wheel");
            wheel=n;
        };
        host.transitions.hide=[&](ui::Scene& scene) {
            Check(!scene.visible && scene.active);
            Hide(&scene==&screens[0]?0:1);
        };
        Check(!vm.Run(setup,"@menu"));
    }
    void Start(Case t) {
        trial=t;wheel=0;
        host.controller=t.Controller();
        Panel(screens[1],t.Wheel()?std::vector<std::string>{"rs_menu_wheel"}:std::vector<std::string>{});
        for (int i=0;i<2;++i) {
            screens[i].visible=t.Visible(i);
            screens[i].active=t.Active(i);
        }
        Check(!vm.Run("i="+std::to_string(t.i),"@case"));
        state.index=99;
        state.Initialize();
        Check(!lua_gettop(vm.Get()) && state.initialized && !state.index);
    }
    void Verify() {
        std::printf(" %d/%u/%u/%u/%u",state.operationsPerFaction,U(state.sounds.size()),
                    U(screens[0].visible),U(screens[1].visible),U(wheel));
        for (auto* cue:{"launch","select"}) {
            const auto* text=state.Sound(cue);
            std::printf(" [%s]",text?text:"<nil>");
        }
    }
    void Stop() {
        state.Shutdown();
        Check(!state.initialized && !lua_gettop(vm.Get()));
    }
};
} // namespace campaignmenu
