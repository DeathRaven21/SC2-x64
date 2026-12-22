#pragma once
#include "EconomyOverlayParams.h"
#include "EconomyTextCache.h"
#include "gpg/Geometry.h"

namespace Moho {
class IUIManager;
namespace draw {
struct EconomyOverlay {
    EconomyOverlayParams params;
    EconomyTextCache labels;
    CD3DFont::Cache* fonts=nullptr; // optional borrowed font source
    bool loaded=false;                                                         // 0x18ca5d5

    CD3DFont::Ptr Font(int height,const char* name) const {
        return fonts ? fonts->Get(height,name):CD3DFont::Get(height,name);
    }
    void AddText(IUIManager&,const std::string&,UserUnit&,                     // 0xa5aa40
                 gpg::Vector3 offset,std::uint32_t color);
};
} // namespace draw
} // namespace Moho
