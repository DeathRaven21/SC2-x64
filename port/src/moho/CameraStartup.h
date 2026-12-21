#pragma once
#include "CameraImpl.h"

namespace Moho {
// The map stays borrowed for subsequent frames. The optional range is in
// zoom units. Use EyeRange() for the eye-to-focus distance in world units.
void ConfigureWorldCamera(CameraImpl&,const STIMap&,draw::Point2 origin,draw::Point2 size,
                          const gpg::Vector3* focus=nullptr,float range=0);
} // namespace Moho
