#pragma once
#include "D3DResources.h"
#include "GlyphRenderer.h"
#include "PrimitiveBatch.h"
#include "PrimPrograms.h"

namespace Moho {
class BatchAtlas;

// The device owns the shader library and resources. Complete a batch and
// destroy it before replacing those objects, including during device loss.
class PrimBatcher final : public PrimitiveBatch, public IGlyphRenderer {
public:
    using Sheet=std::shared_ptr<ID3DTextureSheet>;
    using Target=std::shared_ptr<gpg::gal::RenderTarget>;
    PrimBatcher(CD3DDevice&,BatchAtlas&);
    PrimBatcher(CD3DDevice&,BatchAtlas&,ShaderBindings&);                          // 0x438b50
    ~PrimBatcher() override;                                                       // 0x43a3d0

    using PrimitiveBatch::DrawQuad;
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        PrimitiveBatch::DrawQuad(a,b,c,d);
    }
    void SetControlsAlpha(float value) { mControlsAlpha=value; }                // 0xa4c360
    float ControlsAlpha() const { return mControlsAlpha; }
    void Select(const char* name);                                                 // 0x43a590
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>&) override;            // 0x43a9d0
    void SetSheet(unsigned index,Sheet);                                           // 0x43abf0
    void SetSheet(Sheet sheet) { SetSheet(0,std::move(sheet)); }                   // 0x43ad00
    void SetTarget(const Target&);                                                 // 0x43adb0
    void ReleaseTextures();                                                       // 0x43ae80
    void Override(const std::string& name,bool yuv);                              // 0x43af40
    const PrimPrograms& Programs() const { return mPrograms; }

private:
    struct Release {
        void operator()(ID3DVertexSheet* sheet) const { sheet->Release(); }
        void operator()(ID3DIndexSheet* sheet) const { sheet->Release(); }
    };
    CD3DDevice& mDevice;
    BatchAtlas& mAtlas;
    ShaderBindings& mShaders;
    std::array<std::unique_ptr<ID3DVertexSheet,Release>,4> mVertexSheets;
    std::array<std::unique_ptr<ID3DIndexSheet,Release>,4> mIndexSheets;
    unsigned mVertexIndex=0,mIndexIndex=0;
    std::array<Sheet,3> mSheets;
    Target mTarget;
    std::shared_ptr<CD3DBatchTexture> mTexture;
    gpg::Matrix4 mCombined;
    bool mSent=false;
    float mControlsAlpha=1;                                                      // +0x150
    std::string mSaved;
    bool mTemporary=false,mYuv=false;
    PrimPrograms mPrograms;

    void Submit() override;                                                        // 0x43c680
    void Bind(gpg::gal::Renderer&,unsigned,ID3DTextureSheet*,gpg::gal::RenderTarget*);
    void UploadAndDraw(gpg::gal::Renderer&);
};
} // namespace Moho
