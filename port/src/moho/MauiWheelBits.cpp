#include "MauiWheelBits.h"
#include "D3DResources.h"
#include "gpg/Log.h"
#include "gpg/Texture.h"

namespace Moho {
namespace {
struct WheelBitsInfo final : gpg::RType {
    WheelBitsInfo() {
        gpg::RTYPE_Register(&typeid(CMauiWheelBits),this,".?AVCMauiWheelBits@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiWheelBits);
        auto* base=gpg::RTYPE_Of<CMauiBitmap>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiWheelBits"; }
};
} // namespace

void CMauiWheelBits::RegisterReflection() {
    CMauiBitmap::RegisterReflection();
    static WheelBitsInfo info;
}
gpg::RType* CMauiWheelBits::GetClass() const { return gpg::RTYPE_Of<CMauiWheelBits>(); }
gpg::RRef CMauiWheelBits::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiWheelBits::CMauiWheelBits(const LuaObject& value,CMauiControl* parent)
    : CMauiBitmap(value,parent,"WheelBits") {
    RegisterReflection();
}

void CMauiWheelBits::Dump() {
    CMauiBitmap::Dump();
    gpg::LOG_Printf("CMauiWheelBits");
}

void CMauiWheelBits::AddGeometry(std::size_t index) {
    // The lazy layout variables are Lua callbacks. All ten reads matter,
    // including the second accesses to width, height, left and top.
    const float bottom=mBottom.Get(),right=mRight.Get(),top=mTop.Get(),left=mLeft.Get();
    const float halfWidth=mWidth.Get()*.5f;
    const float centerX=mLeft.Get()+halfWidth;
    const float halfHeight=mHeight.Get()*.5f;
    const float centerY=mTop.Get()+halfHeight;
    const float width=mWidth.Get()-1.f,height=mHeight.Get()-1.f;
    const auto& layer=mLayers.at(index);
    const float dx=((right-left)-(width*layer.u1-layer.u0*width))*.5f;
    const float dy=((bottom-top)-(height*layer.v1-layer.v0*height))*.5f;
    const float x0=dx+left,x1=right-dx,y0=dy+top,y1=bottom-dy;
    const float z=layer.rotation*.1f+float(layer.number);
    const double scaled=double(mLayerColor>>24)*layer.alpha;
    const auto alpha=scaled>=-0x1p63 && scaled<0x1p63 ? std::uint32_t(std::int64_t(scaled)):0u;
    const auto color=(mLayerColor&0xffffffu)|(alpha<<24);
    auto vertex=[&](float x,float y,float u,float v) {
        wheel::Insert(mVertices,mVertices.size(),{x,y,z,color,u,v,centerX,centerY});
    };
    vertex(x0,y0,layer.u0,layer.v0);
    vertex(x1,y0,layer.u1,layer.v0);
    vertex(x1,y1,layer.u1,layer.v1);
    vertex(x0,y1,layer.u0,layer.v1);
    const auto base=std::uint16_t(mIndices.size()/6*4);
    for (unsigned j:{0u,1u,2u,2u,3u,0u})
        wheel::Insert(mIndices,mIndices.size(),std::uint16_t(base+j));
}

void CMauiWheelBits::AddLayer(int number,float u0,float v0,float u1,float v1,float alpha) {
    // The original stack temporary leaves its final word unwritten.
    wheel::Insert(mLayers,mLayers.size(),{number,u0,v0,u1,v1,alpha,0.f});
    AddGeometry(mLayers.size()-1);
}
void CMauiWheelBits::AddColorLayer(int number,float u0,float v0,float u1,float v1) {
    mColorLayer=int(mLayers.size());
    AddLayer(number,u0,v0,u1,v1,1.f);
}

void CMauiWheelBits::SetTextureSheet(ID3DDeviceResources& resources,const char* path) {
    mTextureSheet=resources.LoadTexture(path,nullptr,true);
    if (!mTextureSheet) throw LuaRuntimeError("Missing wheel texture");
    auto dimension=[this](bool width) {
        auto texture=mTextureSheet->GetTexture();
        if (!texture) throw LuaRuntimeError("Missing wheel texture");
        const auto& ctx=texture->GetContext();
        (width?mBitmapWidth:mBitmapHeight).Set(float(int(width?ctx.width:ctx.height)));
    };
    dimension(true);
    dimension(false);
}

// The original slot returns immediately, even if geometry has been built.
void CMauiWheelBits::Draw(PrimitiveBatch&,unsigned) {}
} // namespace Moho
