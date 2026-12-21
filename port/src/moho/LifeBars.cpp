#include "LifeBars.h"
#include "EntityBlueprint.h"
#include "PrimitiveBatch.h"
#include "UserUnit.h"
#include <algorithm>
#include <cmath>

namespace Moho::draw {
namespace {
Point2 ToScreen(gpg::Vector3 p,Point2 size) {                                  // 0xa64190
    return {float(std::floor((double(p.x)+1)*size.x*.5)),
            float(std::floor(-(double(p.y)+1)*size.y*.5+size.y))};
}

float Clamp(float v) {
    return v<1 ? (v<0 ? 0 : v) : 1;
}

struct Bar {
    float amount;
    std::uint32_t color;
};
} // namespace

Point2 EmitLifeBars(PrimitiveBatch& batch,const Camera& camera,const LifeBarStyle& style,
                    const UserEntity& entity,gpg::Vector3 position,int tick,float fraction) {
    const auto& bp=*entity.mBlueprint;
    const auto& pixel=camera.pixel;
    const float scale=1.f/((pixel.y*position.y+pixel.z*position.z)+pixel.x*position.x+pixel.w);
    float width=scale*(bp.mLifeBarSize>0 ? bp.mLifeBarSize : style.width);
    float height=scale*(bp.mLifeBarHeight>0 ? bp.mLifeBarHeight : style.height);
    auto local=ProjectPoint(camera.matrices.view,position);
    local.y-=bp.mLifeBarOffset+style.offset;
    auto center=ToScreen(ProjectPoint(camera.matrices.projection,local),camera.size);
    const float half=width*.5f;
    const float left=center.x-half;
    float top=center.y-height*.5f;
    float health=Clamp(entity.mHealth/entity.mMaxHealth);
    Bar bars[3]={{health,health>style.highThreshold ? style.high :
                         health>style.lowThreshold ? style.medium : style.low}};
    unsigned count=1;
    if (auto* unit=dynamic_cast<const UserUnit*>(&entity)) {
        const auto& g=unit->mUnitVariable.mUnknown2C;
        float shield=std::abs(g[2])<1e-6f ? 0 : g[1]/g[2];
        if (shield>0) bars[count++]={Clamp(shield),style.shield};
        auto next=(count==1 ? g[0]>g[3] : g[0]>-1) ?
            Bar{g[0],style.fuel} : Bar{g[3],style.progress};
        if (g[0]>-1 && g[0]<=0 && std::fmod((double(tick)+fraction)*style.blinkRate,1.)>.5)
            next={1,style.emptyFuel};
        if (next.amount>0) bars[count++]={Clamp(next.amount),next.color};
    }
    auto rectangle=[&](float x,float y,float right,float bottom,std::uint32_t color) {
        batch.DrawQuad({x,y,0},{right,y,0},{right,bottom,0},{x,bottom,0},color);
    };
    float starts[3]{top};
    for (unsigned i=0;i<count;++i) {
        if (i) starts[i]=height+2+starts[i-1];
        rectangle(left,starts[i],left+width,starts[i]+height,0xff000000);
    }
    // Horizontal insets use the width minus one. A zero reading still
    // submits a reversed sliver, and thin fills extend below the border.
    const float fill=std::max((height-2)+1,2.f);
    for (unsigned i=0;i<count;++i)
        rectangle(left+1,starts[i]+1,left+bars[i].amount*(width-1),starts[i]+fill,bars[i].color);
    return {left+half,starts[count-1]+height};
}
} // namespace Moho::draw
