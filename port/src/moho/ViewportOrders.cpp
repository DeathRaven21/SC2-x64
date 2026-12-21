#include "ViewportOrders.h"
#include "ViewportIndicators.h"

namespace Moho::draw {
std::shared_ptr<UICommandGraph> CommandGraphSession::Acquire(UserFrameReceiver& player,
                                                            ViewportOrderTarget& target,
                                                            bool create) {                    // 0xa8c070
    auto graph=current.lock();
    if (!graph && create) {
        graph=target.NewGraph(player);
        current=graph;
    }
    return graph;
}

void CommandGraphSession::Draw(UserFrameReceiver& player,ViewportOrderTarget& target,
                               const Camera& camera,std::uintptr_t context,float fraction) {   // 0xa5e1f0
    if (auto graph=Acquire(player,target,false)) target.DrawGraph(*graph,camera,context,fraction);
}

void ViewportOrders::Prepare(const ViewportIndicators& view,ViewportOrderTarget& target,
                             const OrderVisibility& state) const {                             // 0xc203d0
    if (!view.secondary && state.updateCursor) target.PrepareCursor(view.CurrentCamera());
}

void ViewportOrders::Draw(const ViewportIndicators& view,ViewportOrderTarget& target,
                          const OrderVisibility& state,std::uintptr_t context,
                          float fraction,float) {                                              // 0xc203f0
    const bool show=target.ShiftDown() || state.forceOrders;
    const bool inputAllowed=!state.joystick || !state.controllerMode || *state.controllerMode==1;
    if (!view.secondary && show && !state.Paused() && !state.allowFocusChange &&
        !state.suppressOrders && inputAllowed) {
        if (!graph) graph=session.Acquire(*view.frame,target,true);
        const auto& projection=view.Projection();
        session.Draw(*view.frame,target,projection,context,fraction);
        const auto& sites=view.Projection();
        target.DrawBuildOrders(*view.frame,sites);
    } else graph.reset();
    if (!view.secondary) target.DrawCursor(view.CurrentCamera());
}
} // namespace Moho::draw
