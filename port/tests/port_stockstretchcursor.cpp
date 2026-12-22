#include "stock_frontend_native.h"
#include "StretchCursor.h"
#include "LuaTable.h"
#include "ClientManager.h"
#include "HudReticle.h"
#include "UserResearch.h"
#include "UserWorldInput.h"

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

struct CursorWorld {
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } control;
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserArmyContext player{0};
    UserArmy armies[2];
    UserWorldView world{orders};
    WorldOrderServices services;
    UserWorldInput input{world,services,control};
    UserUnit attacker,enemy;
    void Run(ReticleHost& host,UIReticleManager& m) {
        services.sound={};
        services.controller=true;
        host.world=&input;
        view.lua=host.lua;
        view.army=0;
        orders.player=&player;
        for (unsigned i=0;i<2;++i) {
            armies[i].mConstant.mIndex=i;
            armies[i].mVariable.mSets[ALLIANCE_Enemy].Add(i^1);
            player.armies.push_back(armies+i);
        }
        attacker.mId={1};
        enemy.mId={0x100002};
        view.selected.try_emplace(0,&attacker);
        orders.SetWorldCursor({2,1,1},&enemy,{200,100,0});
        m.target.Set(&enemy);
        host.project=[](gpg::Vector3) { return draw::Point2{120,90}; };
        host.context=[](const WorldCursor&) {
            WorldOrderEvent event;
            event.action=RULEUCC_Attack;
            return event;
        };
        Require(ui::HudReticle(m.Orders(),RULEUCC_Attack,"Attack"),"stock attack reticle");
        m.Update(.25f);
        Require(m.mode==2 && m.Pointer()==2 && m.pointers[2]->visible && m.attack->visible,
                "stock enemy pointer");
        Require(m.buttonX->visible && m.overlays[1]->visible && m.connector->visible,
                "stock attack prompt and connector");
        Require(m.icon->visible && m.icon->style.textures[0]==
                "/textures/ui/common/icons/orders/360_hd_attack_u.dds","stock attack icon");
    }
};

void Test(stockfrontend::Context& context,bool pad,unsigned width,unsigned height) {
    auto& ui=context.ui;
    ui.host.width=width;
    ui.host.height=height;
    ui.host.resolve=[=](const char* name) {
        auto key=ui::ScenePath(name,ui::SceneWindowSuffix().c_str(),pad,width,height,
            [](const char* path) { return !DISK_GetFileSystem()->Resolve(path).empty(); });
        std::printf("scene %s\n",key.c_str());
        return DISK_GetFileSystem()->Resolve(key.c_str());
    };
    CursorWorld world;
    ReticleHost host;
    host.Attach(ui);
    host.lua=context.L;
    host.controller=pad;
    UIReticleManager m(host);
    Require(m.Initialize() && m.panel.enabled,"reticle initialize");
    Require(m.paint.selectColor==0xff00ff00 && m.paint.attackColor==0xffff0000,
            "stock paint colors");
    Require(m.paint.delay==250 && m.paint.minRadius==10 && m.paint.maxRadius==20 &&
            m.paint.minZoom==10 && m.paint.maxZoom==400,"stock paint parameters");
    if (pad) {
        Require(m.panel.scene && m.panel.scene==ui.stack.Find("cursor"),"scene owner");
        Require(m.stretch && m.connector && !m.stretch->visible && !m.connector->visible,
                "connector startup");
        Require(m.buttonA && m.buttonX && m.buttonY && m.floatingY,"buttons");
        Require(m.icon && m.unselected && m.selected && m.attack,"reticle modes");
        for (auto* item:m.pointers) Require(item,"pointer image");
        for (auto* item:m.overlays) Require(item,"overlay");
        Require(m.floatOffset==1 && m.disabledAlpha==.5f && m.upAlpha==.75f && m.downAlpha==1,
                "reticle alpha");
        Require(LuaIsTable(m.ReticleSettings()) && LuaIsTable(m.Orders()),"script tables");
        m.panel.Show(true);
        host.hidden=true;
        m.Enable(true);
        Require(!m.panel.scene->visible && m.Visible(),"hidden world");
        host.hidden=false;
        m.Enable(true);
        Require(m.panel.scene->visible,"restored world");
        world.Run(host,m);
    } else Require(!m.panel.scene && !m.Orders().State(),"desktop path");
    m.Shutdown();
    Require(!m.panel.enabled && !ui.stack.Find("cursor") && !lua_gettop(host.lua),"shutdown");
}
} // namespace

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount mount;
        stockfrontend::Context context;
        if (!gpg::RTYPE_Of<ERuleBPUnitCommandCaps>()) UNIT_RegisterEnums();
        Test(context,false,1280,720);
        Test(context,true,640,480);
        Test(context,true,1920,1080);
        std::puts("stockstretchcursor passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockstretchcursor: %s\n",error.what());
        return 1;
    }
}
