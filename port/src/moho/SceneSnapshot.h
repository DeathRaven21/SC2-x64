#pragma once
#include "Camera.h"
#include "SceneRender.h"
#include "gpg/Str.h"
#include <memory>

struct lua_State;
namespace Moho {
class CD3DDevice;
struct ID3DRenderTarget;

namespace draw {
gpg::Matrix4 SnapProjection(const Camera&,int row,int column);                 // 0x9fec90
void SaveSnapshot(CD3DDevice&,lua_State*,int row,int column,bool single,
                  std::shared_ptr<ID3DRenderTarget> target);                    // 0x9feeb0

template<class Device,class Target,class Sheet,class Directory,class Write>
void CaptureSnapshot(Device& device,int row,int column,bool single,
                     std::shared_ptr<Target> target,std::shared_ptr<Sheet>& scratch,
                     Directory directory,Write write) {
    int number=int(ScreenSnapSettings::sequence);
    auto* renderer=device.GetRenderer();
    device.Stretch(*device.HeadColor(0),*target,nullptr,nullptr,false);
    scratch=device.GetResources()->Readback(*target,scratch);
    auto name=gpg::STR_Printf("%sscreenshot%02i_row%02i_col%02i.bmp",
                              directory().c_str(),number,row,column);
    if (single) name=gpg::STR_Printf("%sscreenshot%02i.bmp",directory().c_str(),number);
    if (renderer && scratch) write(*renderer,scratch->GetTexture(),name);
}
} // namespace draw
} // namespace Moho
