#pragma once
#include "../src/moho/MauiControl.h"
#include "../src/moho/UISceneDisplay.h"

namespace stockplay {
// Text, pings and campaign bitmaps share the PC frame's post-glow draw.
// The player tags them separately to preserve their visibility rules.
// Traverse the shared depth order once, before the first BDF scene
// (0xa01a08, 0xa01a0c). One pass per tag would override control depth.
struct MauiLayers {
    static constexpr unsigned campaign=1;
    template<class Batch,class Text,class Pings>
    static void Draw(Moho::CMauiControl& frame,Batch& batch,int width,int height,
                     bool cinematic,bool world,const Text& labels,const Pings& pings) {
        unsigned mask=cinematic?campaign:0;
        if (world && labels.Active()) mask|=Text::pass;
        if (world && pings.Active()) mask|=Pings::pass;
        Draw(frame,batch,width,height,mask);
    }
    template<class Batch>
    static void Draw(Moho::CMauiControl& frame,Batch& batch,int width,int height,unsigned mask) {
        if (!mask || frame.mChildren.empty()) return;
        // The scripts can create a new label between frame ticks.
        frame.Invalidate();
        frame.RebuildDrawOrder();
        batch.Select("TAlphaBlendLinearSampleNoDepth");
        Moho::ui::SceneDisplay::SetProjection(batch,width,height);
        frame.DrawControls(batch,mask);
        batch.Flush();
    }
};
} // namespace stockplay
