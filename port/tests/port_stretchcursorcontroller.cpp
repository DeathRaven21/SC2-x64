#include "stretchcursorcontroller_fixture.h"
#include "ClientManager.h"
#include "DrawBox.h"
#include "ScriptState.h"
#include "StretchCursor.h"
#include "UserResearch.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace stretchcursor {
using namespace Moho;
struct NativeController {
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    } control;
    ScriptState vm;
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
    UserUnit units[3];
    ui::Element items[count],children[count],alpha[12];
    ui::Scene scene;
    LuaObject hud;
    ReticleHost host;
    UIReticleManager m{host};
    ControllerTrial trial{};
    unsigned builders=0;
    NativeController() {
        host.controller=true;
        host.world=&input;
        services.sound={};
        host.lua=view.lua=vm.Get();
        host.load=[&](const char*,const char*) { return &scene; };
        for (U i=0;i<count;++i) {
            items[i].name=names[i];
            scene.AddLayer(items[i]);
        }
        for (auto& army:armies) {
            army.mConstant.mIndex=unsigned(player.armies.size());
            player.armies.push_back(&army);
        }
        orders.player=&player;
        Check(!vm.Run(commands,"@buttons"));
        lua_getglobal(host.lua,"hud");
        hud=LuaObject(host.lua,-1);
        lua_pop(host.lua,1);
        host.hudOrders=&hud;
        Check(m.Initialize());
        for (U i=0;i<4;++i) m.buttons[i]={nullptr,alpha+3*i,alpha+3*i+1,alpha+3*i+2};
        host.available=[&] { calls+='A';return trial.Builder(builders++); };
        host.refreshBuilders=[&] { calls+='R';return trial.Builders(); };
        host.context=[&](const WorldCursor& point) {
            Check(point.target.Get()==orders.cursorTarget.Get());
            WorldOrderEvent event;
            event.kind=WorldOrderEvent::Kind(trial.Kind(queries));
            event.action=ERuleBPUnitCommandCaps(trial.Action(queries));
            ++queries;calls+='C';
            return event;
        };
        input.selection.bounds=[&](const UserUnit&,draw::Box3f& box) {
            box={{0,trial.Top()-2,0},{{1,0,0},{0,1,0},{0,0,1}},{1,2,1}};
            return true;
        };
        host.projectButton=[&](gpg::Vector3 p) {
            Check(p.x==trial.WX() && p.y==trial.Top()+2.5f && p.z==trial.WZ());
            calls+='P';
            return draw::Point2{p.x+p.y,p.z-p.y};
        };
    }
    void Run(ControllerTrial t) {
        trial=t;builders=0;
        Check(!vm.Run(t.Modal()?"modal=true":"modal=false","@command"));
        view.army=t.Focus();
        host.viewMode=t.State();
        for (U j=0;j<3;++j) {
            auto& set=armies[1].mVariable.mSets[j];
            if ((t.Relation()>>j)&1) set.Add(0);
            else set.Remove(0);
            auto& unit=units[j];
            unit.mId={((j?0:t.Owner())<<20)|(12+j)};
            unit.mPosition={t.WX(),-10,t.WZ()};
            if (t.Selected()&(1u<<j)) view.selected.try_emplace(j,&unit);
        }
        if (t.Reticle()) m.target.Set(&units[0]);
        if (t.Mouse()) orders.cursorTarget.Set(&units[1]);
        host.input.a=t.A();host.input.x=t.X();host.input.y=t.Y();
        input.pad.areaMode=t.Mode();
        m.cursorId=t.Prior();
        m.mode=m.pointer=1;
        for (U i=0;i<count;++i) {
            children[i].SetParent(t.Child()?&items[i]:nullptr);
            items[i].visible=true;
            children[i].visible=false;
        }
        m.icon->style.textures[0]="-";
        for (auto& a:alpha) a.style.opacity=-1;
        auto& r=m.floatingY->rect;
        r={11,13,11+t.Width(),13+t.Height()};
        if (t.Frame()) {
            m.connector=nullptr;
            m.Update(.5f);
        } else m.UpdateController();
        U visible=0,kid=0;
        for (U i=0;i<count;++i) {
            if (items[i].visible) visible|=1u<<i;
            if (children[i].visible) kid|=1u<<i;
        }
        std::array<U,12> opacity{};
        for (U i=0;i<12;++i) opacity[i]=Bits(alpha[i].style.opacity);
        Buttons(m.mode,m.Pointer(),visible,kid,r.x0,r.y0,r.x1,r.y1,
                m.icon->style.textures[0].c_str(),opacity);
        Check(!lua_gettop(host.lua) && m.cursorId==t.Prior());
        m.target.Set(nullptr);
        orders.cursorTarget.Set(nullptr);
        view.selected.clear();
        for (auto& unit:units) Check(!static_cast<UserEntity&>(unit).mWeakHead);
    }
};
} // namespace stretchcursor
int main(int argc,char** argv) {
    Moho::UNIT_RegisterEnums();
    return stretchcursor::Controllers<stretchcursor::NativeController>(argc,argv);
}
