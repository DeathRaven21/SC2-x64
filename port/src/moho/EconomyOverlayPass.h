#pragma once
#include "Camera.h"
#include "CameraUpdate.h"
#include "EconomyOverlay.h"
#include "EconomyOverlaySettings.h"
#include "UserFrame.h"
#include <map>
#include <limits>

namespace Moho::draw {
using EconomyRecords=std::map<unsigned,UserFrameReceiver::Record>;
using EconomyUnits=gpg::managed_fastvector<ScopedWeakPtr<UserUnit>>;
namespace detail {
void DrawEconomyUnits(IGlyphRenderer&,EconomyOverlay&,IUIManager&,const Camera&,
                      const EconomyRecords&,const EconomyUnits&,float);
void PrepareEconomy(EconomyOverlay&,IUIManager&,BatchTextureCache&);
} // namespace detail

// The world view supplies the economy list (+0xb4) separately from its
// general visible-entity list (+0xb0). Keep its original visit order.
template<class Batch>
void DrawEconomyOverlay(Batch& batch,EconomyOverlay& overlay,IUIManager& manager,
                        BatchTextureCache& textures,const Camera& camera,
                        const EconomyRecords& records,const EconomyUnits& visible,
                        float fraction) {                                     // 0xa5ac80
    if (EconomyOverlaySettings::hide) return;
    detail::PrepareEconomy(overlay,manager,textures);
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    auto size=[](float x) {
        return x>=-0x1p31f && x<0x1p31f ? float(int(x)):float(std::numeric_limits<int>::min());
    };
    const float w=size(camera.size.x),h=size(camera.size.y);
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {w/-w-1/w,h/h+1/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    detail::DrawEconomyUnits(batch,overlay,manager,camera,records,visible,fraction);
    batch.Flush();
}
} // namespace Moho::draw
