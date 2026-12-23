#include "../src/moho/HudControllerLua.h"
#include "../src/moho/HudController.h"
#include "../src/moho/HudCommandPanel.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UserSelectionInsert.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"
#include "hudlua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace hudlua {
using namespace Moho;
using namespace Moho::ui;
static void List(char tag,const UserSelection& set) {
    U mask=0;
    for (const auto& entry:set) mask|=1u<<(entry.first->mId.value-12);
    Step(tag,U(set.size())*10+mask);
}
static void Script(ScriptState& vm,const char* s) {
    if (vm.Run(s,"@hudlua")) {
        std::fprintf(stderr,"%s\n",lua_tostring(vm.Get(),-1));
        std::abort();
    }
    Check(!lua_gettop(vm.Get()));
}
static void Run(int count) {
    LuaInitGroups groups;
    HudControllerLuaHost context;
    HudControllerBindings bindings(groups,&context);
    for (auto* f=groups.user.First();f;f=f->Next())
        std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
    ScriptState vm;
    auto* L=vm.Get();
    groups.user.Apply(L);
    Script(vm,init);
    UserUnit units[3];
    for (U i=0;i<3;++i) {
        units[i].mId={12+i};
        lua_getglobal(L,users[i]);
        Check(units[i].Attach(LuaObject(L,-1)));
        lua_pop(L,1);
    }
    {
        UserUnit expired;
        lua_getglobal(L,users[3]);
        Check(expired.Attach(LuaObject(L,-1)));
        lua_pop(L,1);
    }
    Check(lua_gettop(L)==1);
    lua_pop(L,1);
    uiscene::Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    runtime.inputChanged=[](bool on){ Step('L',on); };
    SimConsoleContext view;
    for (int i=0;i<count;++i) {
        Trial t{U(i)};
        std::printf("%d ",i);
        HudControllerHost host{runtime};
        HudController hud{host};
        Scene scene;
        HudCommandPanel commands;
        commands.scene=&scene;
        commands.controller=t.Pad();
        commands.requested=t.Open();
        commands.setup=[](const auto& set){ List('M',set); };
        commands.controllerSlots=[](const auto& set,bool refresh){ Check(!refresh);List('A',set); };
        context.hud=&hud;
        context.scenes=&runtime;
        context.commands=&commands;
        context.view=&view;
        context.active=[&t]{ return t.Active(); };
        context.selection=[](const auto& set){ List('S',set); };
        context.construction=[](const auto& set){ List('C',set); };
        context.highlights=[](const auto& set){ List('H',set); };
        units[2].mDead=(i&32)!=0;
        hud.loadingSave=t.Saved();
        host.controller=t.Pad();
        bool full=false,recalling=false;
        host.top.initialize=[&] { full=true;Step('I'); };
        host.research.initialize=[&] { if (!full) Step('R'); };
        host.research.shutdown=[&] { if (!full) Step('X'); };
        host.top.shutdown=[] { Step('Q'); };
        host.options.refresh=[] { Step('P'); };
        host.reticle.activate=[&](bool on){ if (!recalling) Step('N',on); };
        host.commands.activate=[&](bool){ recalling=true;Step('B'); };
        Script(vm,t.Script().c_str());
        UserSelection direct;
        InsertUserSelection(direct,units,units);
        if (i&8) InsertUserSelection(direct,units+1,units+1);
        context.SelectionChanged(direct);
        full=recalling=false;
        hud.loadingSave=t.Saved();
        Script(vm,t.Saved()?"assert(UIGameIsLoadingSave())":"assert(not UIGameIsLoadingSave())");
        Script(vm,"UITempResearchInit() UITempResearchShutdown() UIGameInit() UIGamePostInit()");
        Script(vm,t.Open()?"UISetNISActive(alpha) UISetLockInput(alpha) UIShowToolTips(alpha)":
                           "UISetNISActive(nil) UISetLockInput(nil) UIShowToolTips(nil)");
        Script(vm,"UIGameActiveRecall() UIGameShutdown()");
        State(commands.requested,runtime.disabled,hud.tipsEnabled);
        context={};
    }
    Script(vm,"assert(not pcall(UIGameSelectionChanged,{expired})) "
              "assert(not pcall(UIGameSelectionChanged,{{}})) "
              "assert(UIGameIsLoadingSave()==false) UIGameInit() UIGamePostInit() "
              "UISetLockInput(true) UIShowToolTips(false) UISetNISActive(true) "
              "UIGameSelectionChanged({alpha}) UIGameActiveRecall() UIGameShutdown()");
}
} // namespace hudlua

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Moho::UserUnit::RegisterReflection();
    hudlua::Run(argc>1?std::atoi(argv[1]):512);
}
