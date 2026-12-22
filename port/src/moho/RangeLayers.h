#pragma once
#include "RangeRenderer.h"
#include "RangeRings.h"
#include "UserWorldView.h"

namespace Moho {
class CD3DDevice;
class CameraImpl;
class ShaderPrograms;

struct RangeView {
    UserFrameReceiver& frames;
    UserOrderContext& orders;
    const WorldCursor& cursor;
    float fraction;
    const MauiKeyInput* keys=nullptr;
    bool areaSelection=false;
    float areaRadius=0;
    gpg::Vector4 areaColor{};
};

struct RangeLayers {
    using Target=std::shared_ptr<gpg::gal::RenderTarget>;
    virtual ~RangeLayers()=default;
    virtual void Draw(const gpg::Vector4&,const RangeRings&,bool cutout)=0;
    virtual void Offset(float x,float y)=0;
    virtual unsigned Width(unsigned head)=0;
    virtual unsigned Height(unsigned head)=0;

    void Render(RangeRenderer&,const RangeView&,unsigned head,float distance,
                const Target& first,const Target& second);                       // 0x9f1860
private:
    void Build(const RangeRenderer&,const RangeView&,RangeRings&);               // 0x9f1d60
    void Area(const RangeView&,RangeRings&);                                     // 0x9f1fa0
    void Rollover(const RangeRenderer&,const RangeView&,RangeRings&);            // 0x9f2450
};

void DrawRanges(RangeRenderer&,CD3DDevice&,ShaderPrograms&,const RangeView&,unsigned head,
                const CameraImpl&,const RangeLayers::Target& first,const RangeLayers::Target& second);
} // namespace Moho
