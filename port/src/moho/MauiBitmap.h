#pragma once
#include "MauiControl.h"
#include "MauiTexture.h"
#include "gpg/Rect.h"

namespace Moho {
struct MauiBitmapMask {
    std::vector<std::uint32_t> words;
    std::size_t stride=0;
};

class CMauiBitmap : public CMauiControl {
public:
    CMauiBitmap(const LuaObject&,CMauiControl* parent=nullptr,std::string name={}); // 0x97b8f0
    ~CMauiBitmap() override;                                                  // 0x97bbe0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x97b750
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x97b770
    void Dump() override;                                                     // 0x97bad0
    bool HitTest(float,float) override;                                        // 0x97c310
    void OnFrame(float) override;                                              // 0x97c5d0
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x97cb90

    void ShareTextures(const CMauiBitmap&);                                    // 0x97bd50
    void AddTexture(const std::shared_ptr<CD3DBatchTexture>&);                 // 0x97be40
    void AddTexture(const std::shared_ptr<ID3DTextureSheet>&);                 // 0x97c070
    void ClearTextures();                                                     // 0x97c1c0
    void SetUV(gpg::Rect2f);
    void Play();
    void Stop();
    void SetFrame(int);
    void Advance();                                                           // 0x97c500
    void SetFramePattern(const std::vector<int>&);                             // 0x97c630
    void SetForwardPattern();                                                 // 0x97c730
    void SetBackwardPattern();                                                // 0x97c800
    void SetPingPongPattern();                                                // 0x97c8d0
    void SetLoopPingPongPattern();                                            // 0x97ca30
    void OverrideTechnique(std::string name);                                  // 0x97cf00

    MauiTextures mTextures;                                                    // +0x130
    MauiLazyVar mBitmapWidth,mBitmapHeight;                                     // +0x140,+0x154
    gpg::Rect2f mUV{0,0,1,1};                                                 // +0x168
    std::unique_ptr<MauiBitmapMask> mMask;                                    // +0x178
    bool mAlphaHitTest=false,mTiled=false;                                     // +0x17c,+0x17d
    float mFrameTime=1.f/12.f;                                                // +0x180
    bool mPlaying=false,mLoop=false;                                           // +0x184,+0x185
    int mFrame=0;                                                             // +0x188
    float mElapsed=0;                                                         // +0x18c
    std::vector<int> mPattern;                                                // +0x190
    std::string mTechnique;                                                   // +0x1a0
    bool mOverride=false;                                                     // +0x1bc
protected:
    const MauiTexture* Current() const;
private:
    void SetDimensions();
    void AppendFrame(int);
};
} // namespace Moho
