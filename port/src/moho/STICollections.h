#pragma once
#include "STIEntityInfo.h"
#include "gpg/fastvector.h"
#include <vector>

namespace Moho {

using STIAttachments=gpg::fastvector_n<SSTIEntityAttachInfo,1>;               // 0x609c10
using STIOrnaments=std::vector<SSTIEntityOrnamentInfo>;                        // 0x609c30
using STIUVManipulators=gpg::fastvector_n<SSTIUVManipulatorInfo,1>;            // 0x609c40
using STIAnimations=std::vector<SSTIUserThreadAnimationInfo>;                  // 0x609c60

void STI_RegisterCollections();

} // namespace Moho
