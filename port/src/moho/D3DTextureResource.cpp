#include "D3DTextureResource.h"
#include <type_traits>

namespace Moho {
namespace {
using Bytes=gpg::MemBuffer<const char>;
using Texture=gpg::gal::Texture;

template<class T> struct TextureTypeInfo final : gpg::RType {
    const char* name;
    TextureTypeInfo(const char* typeName,const char* original) : name(typeName) {
        gpg::RTYPE_Register(&typeid(T),this,original);
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        if constexpr (!std::is_same_v<T,ID3DTextureSheet>) {
            auto* base=gpg::RTYPE_Of<ID3DTextureSheet>();
            AddBase({base->GetName(),base});                                     // 0x44b000, 0x44b0d0
        }
        Finish();
    }
};
} // namespace

void RegisterD3DTextureTypes() {
    static TextureTypeInfo<ID3DTextureSheet> sheet(                               // 0x441eb0
        "ID3DTextureSheet",".?AVID3DTextureSheet@Moho@@");
    static TextureTypeInfo<RD3DTextureResource> texture(                         // 0x441fe0
        "RD3DTextureResource",".?AVRD3DTextureResource@Moho@@");
    static TextureTypeInfo<RD3DDeferredTextureResource> deferred(                 // 0x442d40
        "RD3DDeferredTextureResource",".?AVRD3DDeferredTextureResource@Moho@@");
}

RD3DTextureResource::RD3DTextureResource(ID3DDeviceResources& resources,const char* path)
    : mContext(path),mResources(resources) {}

RD3DTextureResource::RD3DTextureResource(ID3DDeviceResources& resources,const char* path,
                                         const void* data,std::size_t size)
    : mResources(resources) {
    mContext.source=1;
    mContext.name=path;
    if (data && size<=UINT32_MAX)
        mContext.bytes=gpg::CopyMemBuffer(data,static_cast<unsigned>(size));
}

RD3DTextureResource::~RD3DTextureResource() {
    mTexture.reset();
    mContext.bytes={};
    Unlink();
}

bool RD3DTextureResource::SetBytes(Bytes data) {
    mContext.bytes=std::move(data);
    return true;
}

bool RD3DTextureResource::Create() const {
    if (mTexture) return true;
    if (!mContext.bytes.mBegin || !gpg::gal::Device::GetInstance()) return false;
    mContext.format=0;
    mContext.usage=1;
    mContext.source=1;
    mContext.skipLevels=mResources.GetSkipLevels();
    mTexture=gpg::gal::CreateTexture(mContext);
    // The creation attempt consumes the source view even when GAL fails.
    mContext.bytes={};
    return bool(mTexture);
}

void RD3DTextureResource::Reload(const TextureFileReader& read) {
    if (!read) return;
    auto data=read(mContext.name.c_str());
    if (!data.mBegin) return;
    mTexture.reset();
    SetBytes(std::move(data));
    Create();
}

gpg::Vector3 RD3DTextureResource::GetSize() const {
    if (!Create()) return {};
    const auto& c=mTexture->GetContext();
    return {float(int32_t(c.width)),float(int32_t(c.height)),0};
}

std::pair<uint32_t,uint32_t> RD3DTextureResource::GetDimensions() const {
    if (!Create()) return {};
    const auto& c=mTexture->GetContext();
    return {c.width,c.height};
}

uint32_t RD3DTextureResource::GetOption50() const {
    return Create() ? mTexture->GetContext().option50 : 0;
}

std::shared_ptr<Texture> RD3DTextureResource::GetTexture() const {
    Create();
    return mTexture;
}

std::shared_ptr<RD3DTextureResource> CD3DTextureResourceFactory::Load(const char* path) {
    if (!path || !*path || !mRead) return {};
    auto data=mRead(path);
    if (!data.mBegin) return {};
    auto result=std::make_shared<RD3DTextureResource>(mResources,path);
    if (!result->SetBytes(std::move(data))) return {};
    return result;
}

std::shared_ptr<Bytes> CD3DTextureResourceFactory::Preload(const char* path) {
    if (!path || !*path || !mRead) return {};
    auto data=mRead(path);
    if (!data.mBegin) return {};
    return std::make_shared<Bytes>(std::move(data));
}

std::shared_ptr<RD3DTextureResource> CD3DTextureResourceFactory::Finalize(
    const char* path,std::shared_ptr<Bytes> staged) {
    if (!path || !staged) return {};
    auto result=std::make_shared<RD3DTextureResource>(mResources,path);
    if (!result->SetBytes(*staged)) return {};
    return result;
}

RD3DDeferredTextureResource::RD3DDeferredTextureResource(
    ID3DDeviceResources& resources,std::shared_ptr<DeferredResource> request)
    : mRequest(std::move(request)),mResources(resources) {}

RD3DDeferredTextureResource::~RD3DDeferredTextureResource() {
    mSheet.reset();
    mRequest.reset();
    Unlink();
}

bool RD3DDeferredTextureResource::IsReady() const {
    if (!mSheet) {
        if (!mRequest || !mRequest->IsReady()) return false;
        FinishLoad();
    }
    return true;
}

void RD3DDeferredTextureResource::FinishLoad() const {
    if (!mSheet && mRequest)
        mSheet=mResources.LoadTexture(mRequest->GetName(),nullptr,true);
}

std::size_t RD3DDeferredTextureResource::ByteCount() const {
    if (!IsReady()) return 0;
    auto* texture=dynamic_cast<RD3DTextureResource*>(mSheet.get());
    return texture ? texture->mContext.bytes.Size() : 0;
}

gpg::Vector3 RD3DDeferredTextureResource::GetSize() const {
    return IsReady() && mSheet ? mSheet->GetSize() : gpg::Vector3{};
}

std::pair<uint32_t,uint32_t> RD3DDeferredTextureResource::GetDimensions() const {
    return IsReady() && mSheet ? mSheet->GetDimensions() : std::pair<uint32_t,uint32_t>{};
}

uint32_t RD3DDeferredTextureResource::GetOption50() const {
    return IsReady() && mSheet ? mSheet->GetOption50() : 0;
}

std::shared_ptr<Texture> RD3DDeferredTextureResource::GetTexture() const {
    return IsReady() && mSheet ? mSheet->GetTexture() : nullptr;
}

std::shared_ptr<RD3DDeferredTextureResource> CD3DDeferredTextureResourceFactory::Load(
    const char* path) {
    auto request=mRequests ? mRequests->Request(path,gpg::RTYPE_Of<RD3DTextureResource>()) : nullptr;
    return std::make_shared<RD3DDeferredTextureResource>(mResources,std::move(request));
}

} // namespace Moho
