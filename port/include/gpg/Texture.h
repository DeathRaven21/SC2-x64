#pragma once
#include "GraphicsContext.h"
#include "Rect.h"
#include <vector>

struct IDirect3DDevice9;
struct IDirect3DTexture9;
struct IDirect3DBaseTexture9;
struct ID3D10Device;
struct ID3D10Texture2D;

namespace gpg::gal {

struct TextureLock {
    enum : uint32_t { Discard = 1, Read = 2 };
    uint32_t flags = 0, level = 0, pitch = 0;
    void* pixels = nullptr;
};

class Texture {
protected:
    TextureContext context_;
    explicit Texture(const TextureContext& c) : context_(c) {}
public:
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    virtual ~Texture() = default;
    const TextureContext& GetContext() const { return context_; } // 0xbab440, 0xbb82c0
    virtual TextureLock Lock(uint32_t level, const Rect2i&, uint32_t flags) = 0;
    virtual bool Unlock(uint32_t level) = 0;
    bool Unlock(const TextureLock& lock) { return Unlock(lock.level); } // 0xbab560, 0xbb83a0
    virtual void Bind(uint32_t stage) = 0;
    virtual void ToDDS(MemBuffer<char>&) const {}                            // +0x14
};

// Borrow the device and source texture. Only the temporary readback resource
// created by TextureAccess10 is owned here.
class TextureAccess9 : public Texture {
protected:
    IDirect3DDevice9* device_;
    IDirect3DBaseTexture9* texture_;
    bool locked_ = false;
    uint32_t level_ = 0;
public:
    TextureAccess9(const TextureContext&, IDirect3DDevice9*, IDirect3DTexture9*);
    TextureAccess9(const TextureContext& c, IDirect3DDevice9* d, IDirect3DBaseTexture9* t)
        : Texture(c), device_(d), texture_(t) {}
    IDirect3DTexture9* SurfaceTexture() const;
    TextureLock Lock(uint32_t, const Rect2i&, uint32_t) override;
    using Texture::Unlock;
    bool Unlock(uint32_t) override;
    bool Locked() const { return locked_; }
    uint32_t LockedLevel() const { return level_; }
    void Bind(uint32_t stage) override;
};

class TextureAccess10 : public Texture {
protected:
    ID3D10Device* device_;
    ID3D10Texture2D* texture_;
    ID3D10Texture2D* staging_ = nullptr;
    std::vector<TextureLock> locks_;
public:
    TextureAccess10(const TextureContext& c, ID3D10Device* d, ID3D10Texture2D* t)
        : Texture(c), device_(d), texture_(t), locks_(c.levels) {}
    ~TextureAccess10() override;
    TextureLock Lock(uint32_t, const Rect2i&, uint32_t) override;
    using Texture::Unlock;
    bool Unlock(uint32_t) override;
    const TextureLock& LastLock(uint32_t level) const { return locks_.at(level); }
    void Bind(uint32_t) override {} // 0xbb8520
};

ID3D10Texture2D* CopyForRead(ID3D10Device*, ID3D10Texture2D*);

} // namespace gpg::gal
