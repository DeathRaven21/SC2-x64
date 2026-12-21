#include "PrimBatcher.h"
#include "BatchAtlas.h"
#include "D3DDevice.h"
#include "gpg/MatrixMultiply.h"
#include "gpg/PipelineState.h"
#include "gpg/RenderTargets.h"
#include "gpg/Texture.h"
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace gal=gpg::gal;
namespace {
ShaderBindings& Library(CD3DDevice& device) {
    if (auto* shaders=device.GetShaders()) return *shaders;
    throw std::logic_error("PrimBatcher requires a shader library");
}
} // namespace

PrimBatcher::PrimBatcher(CD3DDevice& device,BatchAtlas& atlas)
    : PrimBatcher(device,atlas,Library(device)) {}

PrimBatcher::PrimBatcher(CD3DDevice& device,BatchAtlas& atlas,ShaderBindings& shaders)
    : mDevice(device),mAtlas(atlas),mShaders(shaders),mCombined(mView),mPrograms(shaders) {
    auto* resources=mDevice.GetResources();
    if (!resources) throw std::logic_error("PrimBatcher requires device resources");
    auto* format=resources->GetVertexFormat(2);
    for (auto& v:mVertexSheets) v.reset(resources->CreateVertexSheet(1,MaxVertices,format));
    for (auto& i:mIndexSheets) i.reset(resources->CreateIndexSheet(1,MaxIndices));
}

PrimBatcher::~PrimBatcher() {
    for (auto& v:mVertexSheets) v.reset();
    for (auto& i:mIndexSheets) i.reset();
}

void PrimBatcher::Select(const char* name) {
    mPrograms.Select(name);
    mSent=false;
}

void PrimBatcher::SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) {
    if (!texture) return;
    if (texture->width<mAtlas.Width()/2 && texture->height<mAtlas.Height()/2) {
        if (mTarget || mSheets[0]) Flush();
        auto* bounds=mAtlas.Place(texture);
        if (!bounds) {
            Flush();
            mAtlas.Clear();
            bounds=mAtlas.Place(texture);
        }
        if (!bounds) return;
        mTexture.reset();
        mSheets[0].reset();
        mTarget.reset();
        mBias={bounds->left,bounds->top};
        mScale={bounds->right-bounds->left,bounds->bottom-bounds->top};
    } else {
        if (mTarget || mTexture!=texture) Flush();
        mTexture=texture;
        mSheets[0]=texture->GetSheet(mScale,mBias,mDevice);
        mTarget.reset();
    }
}

void PrimBatcher::SetSheet(unsigned index,Sheet sheet) {
    if (index>=mSheets.size()) return;
    if (mTarget || mSheets[index]!=sheet) Flush();
    mTexture.reset();
    mSheets[index]=std::move(sheet);
    mTarget.reset();
    mBias={0,0};
    mScale={1,1};
}

void PrimBatcher::SetTarget(const Target& target) {
    if (mSheets[0] || mTarget!=target) Flush();
    mTexture.reset();
    mSheets[0].reset();
    mTarget=target;
    mBias={0,0};
    mScale={1,1};
}

void PrimBatcher::ReleaseTextures() {
    mTexture.reset();
    for (auto& sheet:mSheets) sheet.reset();
    mTarget.reset();
}

void PrimBatcher::Override(const std::string& name,bool yuv) {
    if (name==mPrograms.Name()) return;
    Flush();
    mSaved=mPrograms.Name();
    mTemporary=true;
    mYuv=yuv;
    Select(name.c_str());
}

void PrimBatcher::Bind(gal::Renderer& renderer,unsigned index,ID3DTextureSheet* sheet,
                       gal::RenderTarget* target) {
    const auto& binding=mPrograms.Current()[index];
    if (!binding.stages) return;
    for (auto stage:*binding.stages) {
        if (sheet) {
            if (auto texture=sheet->GetTexture()) texture->Bind(stage);
            else if (auto state=renderer.GetPipelineState()) state->ClearTexture(stage);
        } else if (target) {
            target->Bind(stage);
        } else if (auto state=renderer.GetPipelineState()) {
            state->ClearTexture(stage);
        }
        mShaders.SetSampler(stage,binding.sampler);
    }
}

void PrimBatcher::UploadAndDraw(gal::Renderer& renderer) {
    if (mVertices.size()>MaxVertices || mIndices.size()>MaxIndices) return;
    const auto nv=uint32_t(mVertices.size());
    const auto ni=uint32_t(mIndices.size());
    mVertexIndex=(mVertexIndex+1)%4;
    auto& v=mVertexSheets[mVertexIndex];
    auto* stream=v ? v->GetStream(0) : nullptr;
    if (!stream) return;
    void* dst=stream->Lock(0,nv,false,true);
    if (!dst) return;
    std::memcpy(dst,mVertices.data(),nv*sizeof(TextureVertex));
    stream->Unlock();
    mIndexIndex=(mIndexIndex+1)%4;
    auto& i=mIndexSheets[mIndexIndex];
    if (!i) return;
    dst=i->Lock(0,ni,false,true);
    if (!dst) return;
    std::memcpy(dst,mIndices.data(),ni*sizeof(uint16_t));
    i->Unlock();
    v->Bind();
    i->Bind();
    renderer.DrawIndexed({mTopology,nv,ni,0,0});
    v->Unbind();
    i->Unbind();
}

void PrimBatcher::Submit() {
    auto* renderer=mDevice.GetRenderer();
    if (!renderer) return;
    if (mTransformsChanged) {
        mCombined=gal::MultiplyMatrices(mView,mProjection);
        mSent=false;
    }
    if (!mSent) {
        mShaders.SetViewProjection(mCombined);
        mSent=true;
    }
    if (mPrograms.Program()!=-1) mShaders.SetProgram(mPrograms.Program());
    if (!mSheets[0] && !mTarget) {
        if (auto state=renderer->GetPipelineState()) state->ClearTextures();
        auto sheet=mAtlas.GetSheet();
        Bind(*renderer,0,sheet.get(),nullptr);
    } else if (!mTemporary) {
        Bind(*renderer,0,mSheets[0].get(),mTarget.get());
    } else if (mYuv) {
        Bind(*renderer,1,mSheets[0].get(),mTarget.get());
        if (mSheets[1]) Bind(*renderer,2,mSheets[1].get(),nullptr);
        if (mSheets[2]) Bind(*renderer,3,mSheets[2].get(),nullptr);
    }
    UploadAndDraw(*renderer);
    if (mTemporary) {
        // Selection can enter the shader compiler again. It sees an empty
        // queue at this point in 0x43cd68.
        mVertices.clear();
        mIndices.clear();
        mTemporary=false;
        Select(mSaved.c_str());
    }
}

} // namespace Moho
