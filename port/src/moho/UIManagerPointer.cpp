#include "UIManagerPointer.h"
#include "MauiFrame.h"
#include "MauiFrameInput.h"
#include "gpg/Log.h"

namespace Moho {
void UIManagerPointer::Pick(Hit& hit) const {
    if (!position) return;
    auto point=position();
    for (unsigned i=0;i<manager.Clients().size();++i) {
        auto& window=*manager.Clients()[i];
        auto [x,y]=point;
        if (window.toClient) window.toClient(x,y);
        auto [width,height]=window.ClientSize();
        if (x<0 || y<0 || x>=width || y>=height) continue;
        auto* frame=manager.Frame(i);
        hit={i,float(x),float(y),frame?frame->Pick(float(x),float(y)):nullptr};
        return;
    }
    // Outside every client, all caller outputs retain their original bits.
}

void UIManagerPointer::Dump() const {
    if (!position) return;
    auto point=position();
    for (unsigned i=0;i<manager.Clients().size();++i) {
        auto& window=*manager.Clients()[i];
        auto [x,y]=point;
        if (window.toClient) window.toClient(x,y);
        gpg::LOG_Printf("\n\n--- Dumping controls for head #%d at cursor position %d, %d",int(i),x,y);
        if (auto* frame=manager.Frame(i)) frame->DumpAt(float(x),float(y));
    }
    gpg::LOG_Printf("\n**** Mouse input is going to:");
    if (auto* control=MauiFrameInput::HoveredControl()) control->Dump();
}
} // namespace Moho