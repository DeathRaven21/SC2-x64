#pragma once
#include "mauitext_native.h"
#include "econ_label_font.h"
#include "../src/moho/MauiFloatText.h"
#include "../src/moho/MauiFrame.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/UserUnit.h"
#include "../src/moho/UIManager.h"
#include "../src/moho/EconomyOverlay.h"
#include "../src/moho/EconomyOverlaySettings.h"

namespace mauitest {
inline FontGDI MakeFonts() {
    using namespace econfont;
    return {Font,Context,Bitmap,Select,Metrics,Kerning,Discard,ReleaseContext,Align,Draw,Stock,Fill,
            Color,Color,Pixel};
}
template<class Body> int WithCamera(Body run) {
    CameraImpl camera(512,512);
    camera.SetViewport({2,6},{900,540});
    camera.View().SetOrthographic(160,90,1,512);
    camera.View().SetLookAt({71,43,89},{64,0,64},{0,1,0});
    auto& cameras=CameraList::Get();
    cameras.Add(camera);
    int result=run();
    cameras.Remove(camera);
    return result;
}
} // namespace mauitest
