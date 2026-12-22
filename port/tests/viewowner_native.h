#pragma once
#include "mauicontrol_native.h"
#include "viewowner_fixture.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UIWorldView.h"
#include "../src/moho/UserPicking.h"
#include "../src/moho/WorldViewTracking.h"

namespace viewowner {
using namespace Moho;

struct Probe : maui64::State {
    CClientManagerImpl manager{0,0,false};
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext context;
    UserOrderContext orders{driver,db,context};
    WorldOrderServices services;
    CameraList cameras;
    draw::ViewportList views;
    HeightMap heights{256,256};
    STIMap map{heights};
    WorldViewSession host{orders,services,cameras,views};
    Plan plan{};
    std::unique_ptr<CMauiFrame> top;
    std::unique_ptr<CUIWorldView> view;
    unsigned clears=0;

    struct Timer final : WorldViewSession::Timer {
        unsigned id;
        explicit Timer(unsigned i) : id(i) { std::printf(" +%u",id); }
        ~Timer() override { std::printf(" -%u",id); }
        void Start(int) override { Check(false); }
        void Stop() override { Check(false); }
    };

    Probe() {
        context.lua=vm.Get();
        services.map=&map;
        host.preference=[this](const char* name,int fallback) { return plan.Preference(name,fallback); };
        host.newTimer=[](CUIWorldView&,WorldViewPad::Timer id) { return std::make_unique<Timer>(id); };
        host.clearEconomyLabels=[this] { ++clears; };
        RegisterCameraLookup(vm.Get(),cameras);
        Run(script);
        top=std::make_unique<CMauiFrame>(Global("top"));
        Check(lua_gettop(vm.Get())==1 && lua_isnil(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    }
    ~Probe() { WorldViewTracking::Get().Reset(); }
    void Create(Plan p) {
        plan=p;
        services.controller=p.Pad();
        WorldViewSettings::defaultMiniLOD=p.LOD();
        top->SetTargetHead(p.Head());
        Run(("i="+std::to_string(p.n)+" layer={}").c_str());
        view=std::make_unique<CUIWorldView>(Global("layer"),*top,host,p.Name(),p.Priority(),p.Mini(),p.Track());
        Check(!lua_gettop(vm.Get()));
        Print(host.pauseCallback?0xc28210u:0u);
    }
    void Trace() {
        auto& v=*view;
        auto& c=v.CurrentCamera();
        Check(cameras.Cameras().size()==1 && cameras.Find(plan.Name())==&c && c.tracking.terrain==&map);
        Check(views.Entries().size()==1 && views.Entries().front().view==&v);
        Check(&v.session==&host && v.placement);
        auto r=v.GetDerivedObjectRef();
        Check(r.mObj==&v && r.mType==v.GetClass() && r.mType->mSize==sizeof(CUIWorldView));
        Check(!std::strcmp(r.mType->GetName(),"CUIWorldView"));
        std::printf(" %s/%s/%s/%s",v.GetName().c_str(),c.Name(),v.input.cameraName.c_str(),v.input.pad.cue.c_str());
        Print(U(views.Entries().front().head));Print(U(views.Entries().front().priority));
        Print(v.layout.origin.x);Print(v.layout.origin.y);Print(v.layout.size.x);Print(v.layout.size.y);
        Print(v.priority);Print(v.pad.zoomState);
        for (bool b:{v.mNeedsFrameUpdate,v.secondary,v.drawResources,v.input.canConvert,
                     v.input.mouse.inside,v.input.mouse.turning,v.update.primary,v.layout.resetPending,
                     v.cursor.allowTargets,v.pad.disabled,v.moviePlaying,v.pad.stickZoom,
                     v.update.focus.active,v.update.keyboard})
            Print(U(b));
        Print(U(host.primary==&v));Print(U(host.mini==&v));
        Print(U(WorldViewTracking::Get().Subscribed()));Print(U(c.reticleDrift));
        Print(c.View().lod);Print(c.OtherView().lod);
        using S=WorldViewSettings;
        for (auto x:{draw::SelectTolerance,S::extractSnapTolerance,StrategicSettings::zoomLowerBound,
                     S::keyboardPanSpeed,S::keyboardPanMultiplier,S::keyboardRotateSpeed,S::keyboardRotateMultiplier})
            Print(x);
        for (bool b:{S::disableCursorFixing,S::allowPivot,S::autoResetPivot}) Print(U(b));
        c.shake.Start({{0,0,0},1,1,0,1});
        Check(bool(c.shake.Source().mDuration)!=plan.Mini());
        Check((c.MapDistance()>256)!=plan.Mini());
    }
    void CheckOwnership() {
        Run("i=0 world={} mini={} partial={}");
        host.newTimer={};
        host.preference={};
        services.controller=false;
        {
            CUIWorldView a(Global("world"),*top,host,"WorldCamera",10,false,"");
            CUIWorldView b(Global("mini"),*top,host,"MiniMap",1,true,"WorldCamera");
            Check(host.primary==&a && host.mini==&b && context.world==&a.input);
            Check(views.Entries().size()==2 && views.Entries().front().view==&b);
            Check(cameras.Cameras().size()==2 && cameras.Find("WorldCamera")==a.camera);
            a.input.stick.zoom=b.input.stick.zoom=5;
            host.Pause(false);
            Check(a.input.stick.zoom==5);
            host.Pause(true);
            Check(!a.input.stick.zoom && b.input.stick.zoom==5);
            a.SetHidden(true);
            Check(views.Entries().size()==1 && views.Entries().front().view==&b);
            a.SetHidden(false);
            Check(views.Entries().size()==2 && views.Entries().back().view==&a);
        }
        Check(views.Entries().empty() && cameras.Cameras().empty() && !context.world);
        host.newTimer=[](CUIWorldView&,WorldViewPad::Timer id)->std::unique_ptr<WorldViewSession::Timer> {
            if (id==WorldViewPad::Accept) throw std::bad_alloc();
            return {};
        };
        try {
            CUIWorldView failed(Global("partial"),*top,host,"WorldCamera",10,false,"");
            Check(false);
        } catch (const std::bad_alloc&) {}
        Check(views.Entries().empty() && cameras.Cameras().empty() && !context.world);
        Check(!host.primary && !host.mini && !host.pauseCallback && !orders.allowEndMode);
        Check(top->mChildren.empty() && !WorldViewTracking::Get().Subscribed());
        Check(!lua_gettop(vm.Get()));
    }
    void Release() {
        if (plan.n%2) delete static_cast<CMauiControl*>(view.release());
        else delete static_cast<IRenderWorldView*>(view.release());
        Check(!lua_gettop(vm.Get()) && !context.world && !host.pauseCallback && !host.primary && !host.mini);
        Check(cameras.Cameras().empty() && views.Entries().empty() && !WorldViewTracking::Get().Subscribed());
        Check(!orders.allowEndMode && clears==plan.n+1 && top->mChildren.empty());
    }
};
} // namespace viewowner
