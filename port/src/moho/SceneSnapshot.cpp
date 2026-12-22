#include "SceneSnapshot.h"
#include "D3DDevice.h"
#include "FrameDump.h"
#include "UserDirectories.h"
#include <cmath>
#include <utility>

namespace Moho::draw {
gpg::Matrix4 SnapProjection(const Camera& camera,int row,int column) {
    const auto& inverse=camera.inverseProjection;
    auto a=ProjectPoint(inverse,{-1,-1,0}),b=ProjectPoint(inverse,{1,1,0});
    float n=std::fabs(ProjectPoint(inverse,{0,0,0}).z);
    float f=std::fabs(ProjectPoint(inverse,{0,0,1}).z);
    // Retail divides X by the row count and Y by the column count, then
    // advances the X origin by column and the Y origin by row.
    float dx=(b.x-a.x)/float(ScreenSnapSettings::rows);
    float dy=(b.y-a.y)/float(ScreenSnapSettings::columns);
    float x=float(column)*dx+a.x,y=float(row)*dy+a.y;
    float right=x+dx,top=y+dy,w=right-x,h=top-y;
    return gpg::Matrix4{{{n*2.f/w,0,0,0},{0,n*2.f/h,0,0},
                         {(right+x)/w,(top+y)/h,f/(n-f),-1},{0,0,f*n/(n-f),0}}};
}

void SaveSnapshot(CD3DDevice& device,lua_State* state,int row,int column,bool single,
                  std::shared_ptr<ID3DRenderTarget> target) {
    if (!target) return;
    static std::shared_ptr<ID3DTextureSheet> scratch;                          // 0x19373c0,0x10bb890
    CaptureSnapshot(device,row,column,single,std::move(target),scratch,
                    [state] { return UserDirectories::Get().Screenshots(state); },
                    WriteFrameBitmap);
}
} // namespace Moho::draw