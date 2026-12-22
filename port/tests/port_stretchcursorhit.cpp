#include "stretchcursorhit_fixture.h"
#include "StretchCursor.h"
#include "StrategicView.h"
#include "UISceneCheckbox.h"
#include "ClientManager.h"
#include "ScriptState.h"
#include "UserWorldInput.h"
#include "UserResearch.h"
#include "WorldCursorLua.h"
extern "C" {
#include <lua.h>
}

namespace stretchcursor {
using namespace Moho;
struct NativeHit {
    struct Control final : CScriptObject {
        gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
        gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    };
    ScriptState vm;
    CClientManagerImpl client{0,0,false};
    CMarshaller send{client};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    UserArmyContext player{0};
    UserArmy armies[2];
    UserWorldView world{orders};
    WorldOrderServices services;
    Control control;
    UserWorldInput input{world,services,control};
    UserUnit builder,marker;
    std::unique_ptr<UserUnit> units[3];
    StrategicView strategy{&orders};
    StrategicLayer layer;
    ui::Element stretch,connector,button;
    ReticleHost host;
    LuaInitGroups groups;
    std::unique_ptr<UIReticleManager> m;
    NativeHit() {
        auto* L=vm.Get();
        view.lua=host.lua=L;
        host.world=&input;
        view.army=0;
        for (auto& a:armies) {
            a.mConstant.mIndex=unsigned(player.armies.size());
            player.armies.push_back(&a);
            orders.armies.push_back(&a.mVariable);
        }
        orders.player=&player;
        armies[0].mVariable.mPersonality="Human";
        armies[0].mVariable.mSets[ALLIANCE_Enemy].Add(1);
        marker.mId={128};marker.mBuilder.Set(&builder);
        strategy.Created(marker);
        Check(strategy.Find(1));
        host.strategic=&strategy;
        host.widget=[this](const StrategicClump& c) { Check(c.id==1);return &button; };
        strategy.onChange=[this](StrategicView::Change change,const StrategicClump& c) {
            Check(change==StrategicView::Change::Refresh && c.id==1);
            ui::SceneCheckbox{}.SetState(button,c.hover);
        };
        host.dispatch=[this](ui::Element& item,const MauiEvent& e) {
            Check(&item==&button);Event(e.type,e.x,e.y,e.modifiers,e.button);
        };
        UIReticleManager manager(host);
        manager.Register(groups);
        auto* entry=groups.user.First();
        Check(entry && !entry->Next());
        Metadata(entry->Name(),entry->Category(),entry->Help());
        groups.user.Apply(L);
        Check(!vm.Run(query,"@query"));
        Check(!vm.Run("original=StretchCursorHasEnemyTarget widget={}","@alias"));
        lua_getglobal(L,"widget");
        Check(control.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        WorldCursorState state;
        WorldCursorLua cursor(control,input,world,services,state);
        Check(!vm.Run("assert(original==StretchCursorHasEnemyTarget and original()==nil)","@cursor"));
        cursor.stretchEnemy=true;
        Check(!vm.Run("assert(original()==original and original(13)==13)","@cursor"));
        manager.Register(L);
        Check(!vm.Run("assert(original()==nil and original==StretchCursorHasEnemyTarget)","@cursor"));
        Check(!lua_gettop(L));
    }
    void Begin(HitTrial t) {
        m=std::make_unique<UIReticleManager>(host);
        m->Register(vm.Get());
        for (U i=0;i<3;++i) {
            auto& unit=units[i];
            unit=std::make_unique<UserUnit>();
            unit->mId={(i?i&1:t.Owner())<<20 | (i+1)};
            if (t.Selection()&(1u<<i)) view.selected.try_emplace(i,unit.get());
        }
        view.army=t.Focus();
        host.width=t.Width();host.height=t.Height();
        host.restrictTarget=t.Restrict();
        host.controller=t.Pad();
        m->panel.enabled=t.Enabled();
        m->panel.visible=t.Visible();
        m->stretch=&stretch;
        m->connector=&connector;
        stretch.rect={3,5,3+t.CursorW(),5+t.CursorH()};
        connector.visible=true;
        connector.style.textures[0].clear();
        connector.style.image.tiled=true;
        strategy.foreground=t.Foreground()?&layer:nullptr;
        layer.visible=t.Overlay();
        strategy.fading=t.Fading();
        auto* group=strategy.Find(1);
        group->visible=t.Group();
        group->screenX=t.X()+t.Offset();group->screenY=t.Y();
        Check(group->visible==t.Group() && host.widget(*group)==&button);
        button.rect={group->screenX-6,t.Y()-4,group->screenX+7,t.Y()+5};
        button.checked=t.Checked();
        button.buttonState=group->hover=0;
    }
    bool Compare(HitTrial t) {
        UserSelection a,b;
        auto expired=std::make_unique<UserUnit>();
        auto fill=[&](UserSelection& set,U mask) {
            for (unsigned i=0;i<3;++i)
                if (mask&(1u<<i)) set.try_emplace(units[i].get(),units[i].get());
            if (t.Expired()) set.try_emplace(expired.get(),expired.get());
        };
        fill(a,t.A());fill(b,t.B());
        expired.reset();
        return UIReticleManager::SameSelection(a,b);
    }
    void Center() { m->Center(); }
    void Position(int x,int y) { m->Position(x,y); }
    void Activate() { m->ActivateOverlay(); }
    void Clear() { m->ClearOverlay(); }
    void Reset() { m->ResetDash(); }
    void Switch() { host.restrictTarget=!host.restrictTarget; }
    bool Set(U id) { return m->SetTarget(id<3?units[id].get():nullptr); }
    void Expire(U id) { units[id].reset(); }
    void Record() {
        auto& r=stretch.rect;
        Trace(m->Target(),m->IsEnemy(),m->Widget(),m->HasEnemyTarget(),connector.visible,
              connector.style.image.tiled,r.x0,r.y0,r.x1,r.y1,button.buttonState,
              connector.style.textures[0].c_str());
    }
    void Lua() {
        Check(!vm.Run("out=ask()","@query"));
        lua_getglobal(vm.Get(),"out");
        std::printf(" %s",lua_tostring(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    }
    void End() {
        m.reset();
        view.selected.clear();
        for (auto& unit:units) Check(!unit || !static_cast<UserEntity*>(unit.get())->mWeakHead);
        Check(!vm.Run("assert(original()==nil)","@released"));
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    return stretchcursor::Hits<stretchcursor::NativeHit>(argc,argv);
}
