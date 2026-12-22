#include "WorldViewGestures.h"
#include "SelectionBox.h"
#include "UserWorldInput.h"

namespace Moho {
void WorldViewGestures::Draw(IGlyphRenderer& batch) const {
    if (auto* drag=input.SelectionDrag()) DrawSelectionBox(batch,*drag);
}

void WorldViewGestures::Cancel() {
    input.CancelSelection();
}

void WorldViewGestures::StopAxes() {
    auto& stick=input.stick;
    stick.leftX=stick.leftY=stick.turnX=stick.turnY=stick.zoom=0;
}

void WorldViewGestures::Pause(WorldViewGestures* current,bool paused) {
    if (paused && current) {
        current->StopAxes();
        current->Cancel();
    }
}

void WorldViewGestures::Hide(WorldViewPanel& panel) {
    input.stick.waitLeft=input.stick.waitRight=true;
    StopAxes();
    if (input.pad.command) input.pad.command("ui_RenderUnitBars true");
    UserSelection empty;
    input.Services().SetFormationDragging(empty,false);
    Cancel();
    panel.Show(false);
    input.CancelArea();
}

void WorldViewGestures::Show(WorldViewPanel& panel) {
    input.stick.waitLeft=input.stick.waitRight=true;
    panel.Show(true);
}
} // namespace Moho
