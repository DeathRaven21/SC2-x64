#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/ViewportIndicators.h"
#include "../src/moho/UserFrame.h"
#include "indicators_fixture.h"

namespace indicators {
using namespace Moho;

struct Player {
    struct Manager final : CClientManagerImpl {
        Manager() : CClientManagerImpl(0,0,false) {}
        void Broadcast(const CMessage&) override { std::abort(); }
    } manager;
    struct Rules final : RRuleGameRules {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } rules;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext selection;
    UserOrderContext orders{driver,commands,selection};
    std::unique_ptr<UserFrameReceiver> receiver;
    explicit Player(int side) {
        orders.rules=&rules;
        receiver=std::make_unique<UserFrameReceiver>(orders,side,side);
    }
};

struct View final : draw::ViewportIndicators, draw::IndicatorLayers {
    Player first{256},second{512};
    UserFrameReceiver &a=*first.receiver,&b=*second.receiver;
    CameraImpl left{256,256},right{512,512};
    Case data{};
    bool active=false;

    int Index(const CameraImpl& c) const { return &c==&right; }
    int Index(const draw::Camera& c) const { return &c==&right.View(); }
    int Index(const UserFrameReceiver& f) const { return &f==&b; }
    void Swap() {
        if (data.Flag(10)) camera=camera==&left?&right:&left;
        if (data.Flag(11)) frame=frame==&a?&b:&a;
    }
    const draw::Camera& Projection() const override {
        const auto& result=ViewportIndicators::Projection();
        if (active) {
            Show('v',Index(result));
            const_cast<View*>(this)->Swap();
        }
        return result;
    }
    bool SuppressLabels() const override {
        auto result=ViewportIndicators::SuppressLabels();
        if (active) {
            Show('q',-1,-1,result);
            auto* p=const_cast<View*>(this);
            p->secondary=!secondary;
            p->Swap();
        }
        return result;
    }
    void Resources(UserFrameReceiver& f,const draw::Camera& c) override { Show('r',Index(c),Index(f)); }
    void Icons(UserFrameReceiver& f,const CameraImpl& c,float t) override {
        Show('i',Index(c),Index(f),Bits(t)); Swap();
    }
    void Bars(UserFrameReceiver& f,const CameraImpl& c,float t,bool hide) override {
        Show('b',Index(c),Index(f),Bits(t),hide);
    }
    void Projectiles(UserFrameReceiver& f,const CameraImpl& c,float t,float d) override {
        Show('p',Index(c),Index(f),Bits(t),Bits(d)); Swap();
    }
    void ProjectileArcs(UserFrameReceiver& f,const draw::Camera& c,float t) override {
        Show('a',Index(c),Index(f),Bits(t));
    }
    void Economy(const CameraImpl& c,float t) override { Show('e',Index(c),-1,Bits(t)); }
    void SelectionMeshes(const CameraImpl& c,float t) override { Show('s',Index(c),-1,Bits(t)); Swap(); }
    void CullVolume(const CameraImpl& c) override { Show('c',Index(c)); Swap(); }
    void InterpolatedSphere(const CameraImpl& c) override { Show('h',Index(c)); }
    void RenderSpatialDB(const CameraImpl& c) override { Show('w',Index(c)); Swap(); }
    void SessionSpatialDB(UserFrameReceiver& f,const CameraImpl& c) override { Show('d',Index(c),Index(f)); }
    void Orders(std::uintptr_t context,float t,float d) override {
        if (context!=data.Context()) std::abort();
        Show('o',-1,-1,Bits(t),Bits(d));
    }

    void Check(Case test) {
        data=test;
        draw::IndicatorSettings s{test.Flag(0),test.Flag(1),test.Flag(2),test.Flag(3),test.Flag(4),
                                  test.Flag(5),test.Flag(6)};
        secondary=test.Flag(7); drawResources=test.Flag(8); rotated=test.Flag(9);
        for (unsigned k=0;k<2;++k) {
            camera=k?&right:&left;
            camera->settings.farZoom=test.Limit();
            camera->SetViewport({0,0},{test.Aspect(k)*512,512});
            camera->distance=test.Distance(k);
            camera->SetFov(1.f);
            camera->RefreshView();
            Query(&CurrentCamera()==camera && &Projection()==&camera->View() &&
                  &Focus()==&camera->Focus(),Distance(),MaxDistance(),EyeRange(),SuppressLabels());
        }
        camera=test.Flag(1)?&right:&left;
        frame=test.Flag(2)?&b:&a;
        active=true;
        Draw(*this,test.Context(),test.Fraction(),test.Elapsed(),s);
        active=false;
    }
};
} // namespace indicators

int main(int argc,char** argv) {
    indicators::View view;
    return indicators::Run(argc,argv,[&](const auto& t){ view.Check(t); });
}
