#pragma once
#include "DeviceResources.h"
#include "GraphicsBuffer.h"

struct IDirect3DDevice9;
struct IDirect3DVertexBuffer9;
struct IDirect3DIndexBuffer9;
struct ID3D10Device;
struct ID3D10Buffer;

namespace gpg::gal {

template<class Base, class Handle>
class BufferD3D9 final : public Base {
    std::shared_ptr<DeviceResources9> resources_;
    Handle* buffer_ = nullptr;
    std::unique_ptr<unsigned char[]> storage_;
public:
    using Context = typename Base::Context;
    BufferD3D9(std::shared_ptr<DeviceResources9>,IDirect3DDevice9*,const Context&);
    BufferD3D9(const Context&,std::unique_ptr<unsigned char[]>);
    ~BufferD3D9() override;
    Handle* Native() const { return buffer_; }
    void* Lock(uint32_t offset, uint32_t bytes, uint32_t flags) override;
    void Unlock() override;
    static uint32_t AllocatedBytes();
};

template<class Base>
class BufferD3D10 final : public Base {
    ID3D10Device* device_;
    ID3D10Buffer* buffer_ = nullptr;
    ID3D10Buffer* staging_ = nullptr;
public:
    using Context = typename Base::Context;
    BufferD3D10(ID3D10Device*,const Context&);
    ~BufferD3D10() override;
    ID3D10Buffer* Native() const { return buffer_; }
    void* Lock(uint32_t offset, uint32_t bytes, uint32_t flags) override;
    void Unlock() override;
};

using VertexBufferD3D9 = BufferD3D9<VertexBuffer,IDirect3DVertexBuffer9>;
using IndexBufferD3D9 = BufferD3D9<IndexBuffer,IDirect3DIndexBuffer9>;
using VertexBufferD3D10 = BufferD3D10<VertexBuffer>;
using IndexBufferD3D10 = BufferD3D10<IndexBuffer>;

} // namespace gpg::gal
