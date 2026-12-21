#pragma once
#include "gpg/Rect.h"

namespace Moho {
class IResources;
class PrimitiveBatch;
namespace draw {
struct Camera;
struct HeightField;

struct ResourceIconSettings {
    bool enabled=true;                                                        // 0x15205b7
    float distance=75,scale=1;                                                // 0x1526660,0x1526664
};
inline ResourceIconSettings defaultResourceIcons;

struct ResourceIconTarget {
    virtual ~ResourceIconTarget()=default;
    virtual PrimitiveBatch& Queue()=0;
    virtual void Select(const char*)=0;
    virtual bool Bind(const char* texture,unsigned border,unsigned& width,unsigned& height)=0;
    virtual void SetTime(float elapsed)=0;
};

unsigned DrawResourceIcons(ResourceIconTarget&,const Camera&,const IResources&,const HeightField&,
                           gpg::Rect2i playable,float elapsed,
                           const ResourceIconSettings& settings=defaultResourceIcons); // 0xa66b10
} // namespace draw
} // namespace Moho
