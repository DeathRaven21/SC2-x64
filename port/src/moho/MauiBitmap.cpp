#include "MauiBitmap.h"
#include "PrimBatcher.h"
#include "QuadPrimitives.h"
#include "SimVectorCount.h"
#include "gpg/Log.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct BitmapInfo final : gpg::RType {
    BitmapInfo() {
        gpg::RTYPE_Register(&typeid(CMauiBitmap),this,".?AVCMauiBitmap@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiBitmap);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiBitmap"; }
};

void Notify(CScriptObject& c,const char* method,const LuaObject& value={}) {
    std::vector<LuaObject> unused;
    c.Call(method,unused,value);
}
std::uint32_t Pixel(float value) {
    if (!(value>=-0x1p31f && value<0x1p31f)) return 0x80000000u;
    return std::uint32_t(std::int32_t(value));
}
float UV(float value) {
    if (!(value<1)) return 1;
    return value<0?0:value;
}
} // namespace

void CMauiBitmap::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static BitmapInfo info;
}
gpg::RType* CMauiBitmap::GetClass() const { return gpg::RTYPE_Of<CMauiBitmap>(); }
gpg::RRef CMauiBitmap::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiBitmap::CMauiBitmap(const LuaObject& table,CMauiControl* parent,std::string name)
    : CMauiControl(table,parent,std::move(name)),mBitmapWidth(table.State()),mBitmapHeight(table.State()) {
    RegisterReflection();
    auto* L=table.State();
    table.Push();
    if (!mBitmapWidth.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,"BitmapWidth");
    if (!mBitmapHeight.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,"BitmapHeight");
    lua_pop(L,1);
}
CMauiBitmap::~CMauiBitmap()=default;

void CMauiBitmap::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiBitmap");
    const float height=mBitmapHeight.Get(),width=mBitmapWidth.Get();
    gpg::LOG_Printf("Num Textures = %d Width = %.3f Height = %.3f",int(mTextures.size()),width,height);
    gpg::LOG_Printf("uv = %.3f,%.3f %.3f,%.3f",mUV.x0,mUV.y0,mUV.x1,mUV.y1);
    gpg::LOG_Printf("Alpha Hit Test = %s",mAlphaHitTest?"true":"false");
    gpg::LOG_Printf("Num frames = %d Frame rate = %.3f Playing = %s Current Frame = %d",
                    int(mPattern.size()),mFrameTime,mPlaying?"true":"false",mFrame);
}

const MauiTexture* CMauiBitmap::Current() const {
    if (std::size_t(mFrame)>=mPattern.size()) return nullptr;
    const auto frame=std::size_t(mPattern[mFrame]);
    return frame<mTextures.size()?&mTextures[frame]:nullptr;
}
void CMauiBitmap::SetDimensions() {
    if (mTextures.empty()) return;
    mBitmapWidth.Set(mTextures.front().Width());
    if (!mTextures.empty()) mBitmapHeight.Set(mTextures.front().Height());
}
void CMauiBitmap::ShareTextures(const CMauiBitmap& source) {
    if (&source!=this) {
        mTextures.clear();
        InsertMauiTextures(mTextures,0,source.mTextures);
    }
    SetDimensions();
}
void CMauiBitmap::AddTexture(const std::shared_ptr<CD3DBatchTexture>& texture) {
    AppendMauiTexture(mTextures,{texture,{},false});
    if (mTextures.size()==1) SetDimensions();
    else if (texture && texture->width==mTextures.front().Width()) (void)mTextures.front().Height();
}
void CMauiBitmap::AddTexture(const std::shared_ptr<ID3DTextureSheet>& sheet) {
    AppendMauiTexture(mTextures,{{},sheet,true});
    if (mTextures.size()==1) SetDimensions();
}
void CMauiBitmap::ClearTextures() {
    EraseMauiTextures(mTextures,0,mTextures.size());
    mFrame=0;
}
void CMauiBitmap::SetUV(gpg::Rect2f uv) {
    mUV={UV(uv.x0),UV(uv.y0),UV(uv.x1),UV(uv.y1)};
}
bool CMauiBitmap::HitTest(float x,float y) {
    if (!CMauiControl::HitTest(x,y)) return false;
    const float localX=x-mLeft.Get(),top=mTop.Get();
    if (mMask) {
        const auto ix=Pixel(localX);
        const double localY=double(y)-top;
        if (!(localY>=0 && localY<0x1p32)) return false;
        const auto index=std::uint32_t(localY)*mMask->stride+(ix>>5);
        return index<mMask->words.size() && (mMask->words[index]&(1u<<(ix&31)))!=0;
    }
    if (mAlphaHitTest) {
        auto* frame=Current();
        if (frame && frame->batch) return frame->batch->AlphaAt(Pixel(localX),Pixel(y-top))!=0;
    }
    return true;
}

void CMauiBitmap::Play() {
    if (mTextures.size()>1) mPlaying=mNeedsFrameUpdate=true;
}
void CMauiBitmap::Stop() {
    if (mTextures.size()>1) {
        mPlaying=mNeedsFrameUpdate=false;
        Notify(*this,"OnAnimationStopped");
    }
}
void CMauiBitmap::SetFrame(int index) {
    mFrame=std::max(0,std::min(index,int(mPattern.size())-1));
}
void CMauiBitmap::Advance() {
    if (mPattern.size()<=1) return;
    mFrame=std::max(0,int(unsigned(mFrame)+1));
    if (std::size_t(mFrame)>=mPattern.size()) {
        if (mLoop) mFrame=0;
        else {
            mPlaying=mNeedsFrameUpdate=false;
            mFrame=int(mPattern.size())-1;
        }
        Notify(*this,"OnAnimationFinished");
    }
    auto* L=Table().State();
    lua_pushinteger(L,mFrame);
    LuaObject frame(L,-1);
    lua_pop(L,1);
    Notify(*this,"OnAnimationFrame",frame);
}
void CMauiBitmap::OnFrame(float delta) {
    CMauiControl::OnFrame(delta);
    if (!mPlaying) return;
    mElapsed+=delta;
    if (mElapsed>mFrameTime) {
        mElapsed=0;
        Advance();
    }
}

void CMauiBitmap::AppendFrame(int frame) {
    if (mPattern.size()==mPattern.capacity())
        mPattern.reserve(SimVectorAppendCapacity<4>(mPattern.size()));
    mPattern.push_back(frame);
}
void CMauiBitmap::SetFramePattern(const std::vector<int>& pattern) {
    if (&pattern==&mPattern) {
        auto copy=pattern;
        SetFramePattern(copy);
        return;
    }
    mPattern.clear();
    for (int frame:pattern) AppendFrame(std::max(0,std::min(frame,int(mTextures.size())-1)));
}
void CMauiBitmap::SetForwardPattern() {
    mPattern.clear();
    for (int i=0;i<int(mTextures.size());++i) AppendFrame(i);
}
void CMauiBitmap::SetBackwardPattern() {
    mPattern.clear();
    for (int i=int(mTextures.size())-1;i>=0;--i) AppendFrame(i);
}
void CMauiBitmap::SetPingPongPattern() {
    SetForwardPattern();
    for (int i=int(mTextures.size())-2;i>=0;--i) AppendFrame(i);
}
void CMauiBitmap::SetLoopPingPongPattern() {
    SetForwardPattern();
    for (int i=int(mTextures.size())-2;i>0;--i) AppendFrame(i);
}
void CMauiBitmap::OverrideTechnique(std::string name) {
    mOverride=true;
    mTechnique=std::move(name);
}
void CMauiBitmap::Draw(PrimitiveBatch& batch,unsigned) {
    if (mPattern.empty() || mTextures.empty()) return;
    const float bottom=mBottom.Get(),right=mRight.Get(),top=mTop.Get(),left=mLeft.Get();
    const gpg::Rect2f rect{left,top,right,bottom};
    const auto* current=Current();
    if (!current) return;
    MauiTexture texture=*current;
    auto* render=dynamic_cast<PrimBatcher*>(&batch);
    if (mOverride && render) render->Override(mTechnique,false);
    if (texture.direct?bool(texture.sheet):bool(texture.batch)) {
        if (texture.direct) {
            if (render) render->SetSheet(texture.sheet);
        } else if (auto* glyphs=dynamic_cast<IGlyphRenderer*>(&batch))
            glyphs->SetTexture(texture.batch);
        if (mTiled) {
            const float u=(right-left)/texture.Width(),v=(bottom-top)/texture.Height();
            draw::DrawTiledQuad(batch,rect,{0,0,u,v},rect,mColor);
        } else if (mRotation!=0) {
            draw::DrawRotatedQuad(batch,rect,mUV,rect,mColor,{mRotationX,mRotationY},mRotation);
        } else draw::DrawClippedQuad(batch,rect,mUV,rect,mColor);
    }
    if (mOverride) batch.Flush();
}
} // namespace Moho
