#pragma once
#include "GraphicsContext.h"
#include <memory>

namespace gpg::gal {

// Both interfaces take byte ranges. The index element size is a property
// of the buffer context, independent of the units used by Lock.
template<class C>
class GraphicsBuffer {
protected:
    C context_;
    bool locked_ = false;
    void* mapped_ = nullptr;
    explicit GraphicsBuffer(const C& c) : context_(c) {}
public:
    using Context = C;
    enum : uint32_t { Discard = 1, Read = 2, NoOverwrite = 4 };
    GraphicsBuffer(const GraphicsBuffer&) = delete;
    GraphicsBuffer& operator=(const GraphicsBuffer&) = delete;
    virtual ~GraphicsBuffer() = default;
    const C& GetContext() const { return context_; }
    virtual void* Lock(uint32_t offset, uint32_t bytes, uint32_t flags) = 0;
    virtual void Unlock() = 0;
    bool Locked() const { return locked_; }
    void* Mapping() const { return mapped_; }
};

class IndexBuffer : public GraphicsBuffer<IndexBufferContext> {
protected:
    using GraphicsBuffer::GraphicsBuffer;
};
class VertexBuffer : public GraphicsBuffer<VertexBufferContext> {
protected:
    using GraphicsBuffer::GraphicsBuffer;
public:
    virtual bool QueryFlag() const { return false; } // 0xbac8e0
};

inline uint32_t BufferBytes(const IndexBufferContext& c) {
    return c.count * (c.format==1 ? 2u : 4u);
}
inline uint32_t BufferBytes(const VertexBufferContext& c) {
    return c.count*c.stride;
}

} // namespace gpg::gal
