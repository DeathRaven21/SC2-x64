#include "../src/moho/CameraImpl.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UICommandGraph.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/ViewportIndicators.h"
#include "../src/moho/ViewportOrders.h"
#include "vieworders_fixture.h"

namespace orders {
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

struct Test final : draw::ViewportOrderTarget,draw::ViewportIndicators {
    Player player{256};
    CameraImpl active{256,256};
    UserWorldView world{player.orders};
    WorldOrderServices services;
    draw::CommandGraphSession session;
    std::shared_ptr<UICommandGraph> owner,pin;
    draw::ViewportOrders overlay{session,owner};
    State state;
    unsigned live=0,created=0;
    Test() {
        camera=&active;
        frame=player.receiver.get();
        NewGraph(*frame).reset();
        if (live) std::abort();
    }
    void Begin() {
        if (live || owner || pin || session.current.use_count()) std::abort();
        created=0;
    }
    void Pin() { pin=session.Acquire(*frame,*this,true); }
    void Unpin() { pin.reset(); }
    void End() {
        owner.reset();
        session.current.reset();
        if (live) std::abort();
    }
    void Draw(const State& v) {
        state=v;
        secondary=v.secondary;
        draw::OrderVisibility flags{v.paused,v.pending,v.pendingPause,v.localPause,v.local,
                                    v.focus,v.update,v.force,v.suppressed,v.joystick,
                                    v.mode<0?nullptr:&state.mode};
        overlay.Prepare(*this,*this,flags);
        overlay.Draw(*this,*this,flags,v.context,v.fraction,v.elapsed);
        if (std::get_deleter<std::default_delete<UICommandGraph>>(owner)) std::abort();
        std::printf("[%u,%ld]",owner?created:0u,session.current.use_count());
    }
    bool ShiftDown() override {
        std::putchar('k');
        return state.shift;
    }
    const draw::Camera& Projection() const override {
        std::putchar('v');
        return ViewportIndicators::Projection();
    }
    std::shared_ptr<UICommandGraph> NewGraph(UserFrameReceiver& f) override {
        if (live || &f!=frame) std::abort();
        live=++created;
        std::printf("+%u",live);
        return std::shared_ptr<UICommandGraph>(new UICommandGraph(player.orders,world,services),
            [this](UICommandGraph* graph) {
                std::printf("-%u",live);
                live=0;
                delete graph;
            });
    }
    void PrepareCursor(const CameraImpl& c) override {
        if (&c!=camera) std::abort();
        std::putchar('p');
    }
    void DrawGraph(UICommandGraph& g,const draw::Camera& projection,
                   std::uintptr_t arg,float fraction) override {
        if (&g!=owner.get() || &projection!=&active.View() || arg!=state.context ||
            Bits(fraction)!=Bits(state.fraction)) std::abort();
        if (state.release) owner.reset();
        std::printf("g%u:%ld",live,session.current.use_count());
    }
    void DrawBuildOrders(UserFrameReceiver& f,const draw::Camera& c) override {
        if (&f!=frame || &c!=&active.View()) std::abort();
        std::putchar('b');
    }
    void DrawCursor(const CameraImpl& c) override {
        if (&c!=camera) std::abort();
        std::putchar('c');
    }
};
} // namespace orders

int main(int argc,char** argv) {
    orders::Test test;
    return orders::Run(argc,argv,test);
}
