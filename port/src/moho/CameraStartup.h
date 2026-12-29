#pragma once
#include "CameraImpl.h"

namespace Moho {
// The map stays borrowed for subsequent frames. The optional range is in
// zoom units. Use EyeRange() for the eye-to-focus distance in world units.
void ConfigureWorldCamera(CameraImpl&,const STIMap&,draw::Point2 origin,draw::Point2 size,
                          const gpg::Vector3* focus=nullptr,float range=0);
// Start a world view with the defaults already loaded for this map.
void FocusWorldCamera(CameraImpl&,const STIMap&,draw::Point2 origin,draw::Point2 size,
                      const gpg::Vector3* focus,float range);
// Fresh campaign cinematics save the world overview before moving the
// camera. The script can override its focus and zoom on restoration.
void ConfigureCampaignCamera(CameraImpl&,const STIMap&,draw::Point2 origin,draw::Point2 size,
                             float widthScale=CameraSettings{}.extraWidth);
} // namespace Moho
