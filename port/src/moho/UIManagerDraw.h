#pragma once
#include "UIManager.h"
#include "MauiCursor.h"
#include "MauiFrame.h"
#include "PrimitiveBatch.h"
#include "UISceneDisplay.h"

namespace Moho {
// A draw takes width from the first query and height from the second.
// The reset path takes its samples in the opposite order.
template<class Batch>
void SetUIProjection(const CUIManager& manager,unsigned head,Batch& batch) {    // 0xa4d080
    auto& client=*manager.Clients()[head];
    int width=client.ClientSize().first;
    int height=client.ClientSize().second;
    ui::SceneDisplay::SetProjection(batch,width,height);
    batch.SetControlsAlpha(manager.ControlsAlpha());
}

// Pass 4 precedes the scene layer. Pass 8 is followed by the PC scenes.
template<class Batch>
void DrawUIControls(const CUIManager& manager,unsigned head,Batch& batch,
                    unsigned pass) {                                          // 0xa4d250,0xa4d2b0
    SetUIProjection(manager,head,batch);
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    if (auto* frame=manager.Frame(head)) frame->DrawControls(batch,pass);
    batch.Flush();
}

template<class Batch>
void DrawUICursor(const CUIManager& manager,unsigned head,Batch& batch,
                  MauiPointer pointer) {                                       // 0xa4d310
    if (auto* cursor=manager.Cursor();cursor && cursor->mQuad) {
        SetUIProjection(manager,head,batch);
        batch.Select(manager.CursorShader().c_str());
        pointer.screen=manager.MousePosition();
        if (auto* current=manager.Cursor())
            current->Draw(batch,pointer,[&](const CursorSheet& sheet){ batch.SetSheet(sheet); });
        batch.Flush();
    }
}
} // namespace Moho