#include "mauicontrol_native.h"
#include "mauibitmap_fixture.h"
#include "shape_batch.h"
#include "../src/moho/MauiBitmap.h"
#include "../src/moho/BatchTexture.h"
#include "../src/moho/D3DResources.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Batch : CD3DBatchTexture {
    U id;
    explicit Batch(U i):CD3DBatchTexture(W(i),H(i),0),id(i) {}
    void CopyTo(void*,U) const override { std::abort(); }
    std::uint8_t AlphaAt(U x,U y) const override { return Alpha(id,x,y); }
};
struct Sheet : ID3DTextureSheet {
    U id;
    explicit Sheet(U i):id(i) {}
    gpg::Vector3 GetSize() const override { return {W(id)+.5f,H(id)+.25f,1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) std::printf(" {%s}",text.c_str());
    }
};
struct Native : maui64::State {
    std::unique_ptr<CMauiBitmap> image,shared;
    shapes::Session batch;
    void Build(U) {
        Run(bitmapScript);
        image=std::make_unique<CMauiBitmap>(Global("picture"),nullptr,"tile");
        shared=std::make_unique<CMauiBitmap>(Global("shared"));
        Check(image->GetDerivedObjectRef().mObj==image.get());
    }
    void Append(U i,bool direct) {
        if (direct) image->AddTexture(std::make_shared<Sheet>(i));
        else image->AddTexture(std::make_shared<Batch>(i));
    }
    void Share() {
        shared->ShareTextures(*image);
        std::printf(" %u %08x %08x",U(shared->mTextures.size()),
            Bits(shared->mBitmapWidth.Get()),Bits(shared->mBitmapHeight.Get()));
    }
    void Set(U n) {
        auto& c=*image;
        switch (n%5) {
        case 0: c.SetFramePattern(Sequence(n));break;
        case 1: c.SetForwardPattern();break;
        case 2: c.SetBackwardPattern();break;
        case 3: c.SetPingPongPattern();break;
        case 4: c.SetLoopPingPongPattern();break;
        }
        Pattern(c.mPattern.data(),U(c.mPattern.size()),U(c.mPattern.capacity()));
        c.SetFrame(int(n%11)-2);
        c.SetUV({-.25f,.125f,1.5f,.875f});
        c.mAlphaHitTest=n&1;
        c.mTiled=n&2;
        c.mRotation=(n&4)?.25f:0;
        c.mRotationX=12.25f;c.mRotationY=5.5f;
        c.mLoop=n&8;
        c.Play();
        if (n&16) {
            c.mMask=std::make_unique<MauiBitmapMask>();
            c.mMask->stride=2;
            for(U i=0;i<14;++i) c.mMask->words.push_back(MaskWord(i));
        }
        if (n&64) c.OverrideTechnique("test");
        if (n%37==0) { Log out;c.Dump(); }
    }
    bool Hit(float x,float y) { return image->HitTest(x,y); }
    void Draw(U) { image->Draw(batch,1);batch.Flush(); }
    void Tick(float dt) {
        image->OnFrame(dt);
        Status(image->mFrame,image->mPlaying,image->mNeedsFrameUpdate,image->mElapsed);
    }
    void End() {
        image->Advance();
        image->Stop();
        image->ClearTextures();
        Status(image->mFrame,image->mPlaying,image->mNeedsFrameUpdate,image->mElapsed);
        image.reset();
        shared.reset();
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
