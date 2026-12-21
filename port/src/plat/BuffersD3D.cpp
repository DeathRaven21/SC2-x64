#include "gpg/BuffersD3D.h"
#include <atomic>
#include <type_traits>
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>

namespace gpg::gal {

// 0x18ca7a0 and 0x18ca7a4. Keep 32-bit wraparound on x64.
template<class Base>
static std::atomic<uint32_t> allocated9{0};

template<class B,class T>
uint32_t BufferD3D9<B,T>::AllocatedBytes() { return allocated9<B>.load(); }

// 0xb9c740, 0xb9c820 and 0xbac9d0, 0xba87c0.
template<class B,class T>
BufferD3D9<B,T>::BufferD3D9(std::shared_ptr<DeviceResources9> resources,
                            IDirect3DDevice9* device,const Context& c)
    : B(c), resources_(std::move(resources)) {
    const DWORD usage = D3DUSAGE_WRITEONLY | (c.usage==2 ? D3DUSAGE_DYNAMIC : 0);
    const auto pool = c.usage==2 || (resources_ && resources_->extended) ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
    if constexpr (std::is_same_v<B,VertexBuffer>) {
        device->CreateVertexBuffer(BufferBytes(c),usage,0,pool,&buffer_,nullptr);
    } else {
        const auto format = c.format==1 ? D3DFMT_INDEX16 : D3DFMT_INDEX32;
        device->CreateIndexBuffer(BufferBytes(c),usage,format,pool,&buffer_,nullptr);
    }
    allocated9<B> += BufferBytes(c);
}

// The raw-storage release branch in the original shares a pointer slot with
// the COM object. Keep these ownership forms distinct on x64.
template<class B,class T>
BufferD3D9<B,T>::BufferD3D9(const Context& c,std::unique_ptr<unsigned char[]> storage)
    : B(c), storage_(std::move(storage)) {
    this->context_.flag = true;
    allocated9<B> += BufferBytes(c);
}

// 0xba89a0 (index), 0xbacbb0 (vertex).
template<class B,class T>
BufferD3D9<B,T>::~BufferD3D9() {
    if (buffer_) {
        if (resources_) resources_->Release(buffer_);
        else buffer_->Release();
    }
    storage_.reset();
    allocated9<B> -= BufferBytes(this->context_);
}

// 0xba88c0, 0xbacad0. Only the vertex operation tests the third bit.
template<class B,class T>
void* BufferD3D9<B,T>::Lock(uint32_t offset,uint32_t bytes,uint32_t flags) {
    if (!buffer_) return nullptr;
    DWORD access = 0;
    if (flags & B::Discard) access |= D3DLOCK_DISCARD;
    if (flags & B::Read) access |= D3DLOCK_READONLY;
    if (std::is_same_v<B,VertexBuffer> && (flags & B::NoOverwrite)) access |= D3DLOCK_NOOVERWRITE;
    buffer_->Lock(offset,bytes,&this->mapped_,access);
    this->locked_ = true;
    return this->mapped_;
}

template<class B,class T>
void BufferD3D9<B,T>::Unlock() { // 0xba8910, 0xbacb30
    if (buffer_) buffer_->Unlock();
    this->locked_ = false;
    this->mapped_ = nullptr;
}

// 0xbb12f0, 0xbb1410, 0xbb87b0, 0xbb8910 and 0xbb7280.
template<class B>
BufferD3D10<B>::BufferD3D10(ID3D10Device* d,const Context& c) : B(c), device_(d) {
    D3D10_BUFFER_DESC desc{};
    desc.ByteWidth = BufferBytes(c);
    desc.Usage = c.usage==2 ? D3D10_USAGE_DYNAMIC : D3D10_USAGE_DEFAULT;
    desc.BindFlags = std::is_same_v<B,VertexBuffer> ? D3D10_BIND_VERTEX_BUFFER : D3D10_BIND_INDEX_BUFFER;
    desc.CPUAccessFlags = c.usage==2 ? D3D10_CPU_ACCESS_WRITE : 0;
    device_->CreateBuffer(&desc,nullptr,&buffer_);
    desc.Usage = D3D10_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D10_CPU_ACCESS_WRITE;
    device_->CreateBuffer(&desc,nullptr,&staging_);
    device_->AddRef();
}

template<class B>
BufferD3D10<B>::~BufferD3D10() { // 0xbb7460, 0xbb8960
    if (buffer_) buffer_->Release();
    if (staging_) staging_->Release();
    device_->Release();
}

template<class B>
void* BufferD3D10<B>::Lock(uint32_t offset,uint32_t,uint32_t flags) { // 0xbb7390, 0xbb8890
    if (!staging_) return nullptr;
    uint32_t mode = ((flags>>1) | (flags<<1)) & 3;
    staging_->Map(mode ? D3D10_MAP(mode) : D3D10_MAP_WRITE,0,&this->mapped_);
    this->locked_ = true;
    if constexpr (std::is_same_v<B,VertexBuffer>) {
        if (this->mapped_) return static_cast<unsigned char*>(this->mapped_)+offset;
    }
    return this->mapped_;
}

template<class B>
void BufferD3D10<B>::Unlock() { // 0xbb73d0, 0xbb88d0
    if (staging_) staging_->Unmap();
    if (buffer_ && staging_)
        device_->CopySubresourceRegion(buffer_,0,0,0,0,staging_,0,nullptr);
    this->locked_ = false;
    this->mapped_ = nullptr;
}

template class BufferD3D9<VertexBuffer,IDirect3DVertexBuffer9>;
template class BufferD3D9<IndexBuffer,IDirect3DIndexBuffer9>;
template class BufferD3D10<VertexBuffer>;
template class BufferD3D10<IndexBuffer>;

} // namespace gpg::gal
