// Moho::CD3DDevice (x86 vtable 0x133fb7c) translates game resource
// references and draw ranges into commands for the active GAL renderer.
#pragma once
#include "D3DDeviceHost.h"
#include "gpg/Renderer.h"
#include <array>
#include <memory>

namespace Moho {

class CD3DDevice {
    struct List : gpg::DListNode {
        ~List() { Unlink(); }                                                    // 0x433e90
    } mListeners;
public:
    static inline int graphicsFidelity = 2, graphicsFidelitySupported = 2;         // 0x15277f8, 0x15277fc
    static inline int shadowFidelity = 2, shadowFidelitySupported = 3;             // 0x1527800, 0x1527804
    static inline int waterFidelity = 3, waterFidelitySupported = 3;               // 0x1527808, 0x152780c
    static inline bool useRefRast = false, noPureDevice = false;                 // 0x18ca46a, 0x18ca474
    static inline bool windowsCursor = false;                                     // 0x18ca476
    static inline bool forceSoftwareVP = false, forceDebug = false;              // 0x18ca46b, 0x18ca475
    static CD3DDevice& Get();                                                    // 0x4332a0
    CD3DDevice() = default;                                                      // 0x433d30
    CD3DDevice(const CD3DDevice&) = delete;
    CD3DDevice& operator=(const CD3DDevice&) = delete;
    ~CD3DDevice() = default;                                                     // 0x433f10

    using Point = gpg::gal::CursorContext::Point;
    struct Pair { uint32_t x, y; };
    using Color = std::shared_ptr<ID3DRenderTarget>;
    using Depth = std::shared_ptr<ID3DDepthStencil>;
    using Texture = std::shared_ptr<ID3DTextureSheet>;

    void SetResources(std::unique_ptr<D3DDeviceServices> resources);
    void Subscribe(D3DDeviceListener& listener) { listener.MoveToTailOf(&mListeners); }
    void Broadcast(const SD3DDeviceEvent&);
    bool Initialize(ID3DDeviceClient& client, const CommandLine&);
    bool Reset(const gpg::gal::DeviceContext& context);
    bool Reset();
    void Shutdown();
    void SetSamples(int32_t packed);
    void RenderFrame();
    ID3DDeviceClient* GetClient() const { return mClient; }                     // 0x431480
    bool Refresh() { mClient->Refresh(true,nullptr); return true; }              // 0x431490
    D3DDeviceServices* GetResources() const { return mResources.get(); }         // 0x4318e0
    D3DShaderLibrary* GetShaders() const { return mShaders.get(); }              // 0x4318f0
    Texture CloneTexture(Texture src, uint32_t format, bool alternate);

    void Slot00() {}                                                             // 0x42fe70
    gpg::gal::Renderer* GetRenderer() const;                                      // 0x42fe80
    unsigned AdapterClass(unsigned head) const;                                  // 0x42fe90
    uint32_t Width(unsigned head) const;                                         // 0x4314b0
    uint32_t Height(unsigned head) const;                                        // 0x4314e0
    Pair Size(unsigned head) const;                                              // 0x431510
    float AspectRatio(unsigned head) const;                                      // 0x431540
    void ApplyCursor();                                                          // 0x431590
    void ShowCursor(bool visible);                                               // 0x4315b0
    bool SetCursor(Point hotspot, Texture texture);                               // 0x4315f0
    void GetViewport(Pair& position, Pair& size, float& nearZ, float& farZ) const;// 0x4317f0
    void SetViewport(Pair position, Pair size, float nearZ, float farZ);           // 0x431880

    Color HeadColor(unsigned head) const { return mColors[head]; }               // 0x431900
    Depth HeadDepth(unsigned head) const { return mDepths[head]; }               // 0x431930
    Color GetColor() const { return mColor; }                                    // 0x431960
    Depth GetDepth() const { return mDepth; }                                    // 0x431990
    void SetColor(const Color& c) { mColor = c; }                                // 0x4319c0
    void SetDepth(const Depth& d) { mDepth = d; }                                // 0x431a10
    Color DefaultColor() const { return mDefaultColor; }                          // 0x431a60
    Depth DefaultDepth() const { return mDefaultDepth; }                          // 0x431a90
    void BeginScene();                                                           // 0x431ac0
    void BeginScene(unsigned head, bool clear, uint32_t argb, float z, uint32_t mask);
    void BeginScene(ID3DRenderTarget&, ID3DDepthStencil&, bool clear, uint32_t argb, float z, uint32_t mask);
    void Clear(unsigned head, bool clear, uint32_t argb, float z, uint32_t mask);
    void Clear(ID3DRenderTarget&, ID3DDepthStencil&, bool clear, uint32_t argb, float z, uint32_t mask);
    void EndScene();                                                             // 0x431ea0

    void ResetCounters();
    int AddPrimitives(int delta, bool unit);
    int AddVertices(int delta, bool unit);
    int AddQuadBatches(int delta);
    int AddTextBatches(int delta);

    bool Draw(const VertexRange&, uint32_t topology);
    void Bind(ID3DVertexSheet&, ID3DIndexSheet&);
    void Unbind();
    bool DrawIndexed(uint32_t vertices, int32_t base, uint32_t indices, uint32_t first, uint32_t topology);
    bool DrawIndexed(const VertexRange&, const IndexRange&, uint32_t topology);
    bool DrawIndexed(ID3DVertexSheet&, ID3DIndexSheet&, uint32_t topology);
    bool DrawSlotE8(uint32_t topology, uint32_t vertices, uint32_t indices, uintptr_t a, uintptr_t b, uintptr_t c);
    bool DrawSlotE8(uint32_t topology, uint32_t unused, uint32_t vertices, uint32_t first, uint32_t indices,
                    uintptr_t a, uintptr_t b, uintptr_t c);
    void SetColorWrite(bool color, bool alpha);
    uint32_t GetThreadId() const;
    bool OnDeviceThread() const;

    void CopyTexture(const Texture& src, const Texture& dst, const RECT* from, const RECT* to);
    void CopyTexture(ID3DTextureSheet& src, ID3DTextureSheet& dst, const RECT* from, const RECT* to);
    void UpdateTexture(const Texture& src, const Texture& dst);
    void Stretch(const Color& src, const Color& dst, const RECT* from, const RECT* to, bool linear);
    void Stretch(ID3DRenderTarget& src, ID3DRenderTarget& dst, const RECT* from, const RECT* to, bool linear);
    void Readback(const Color& src, const Texture& dst);
    void Readback(ID3DRenderTarget& src, ID3DTextureSheet& dst);

    void SetBlankFrame(bool enabled) { mBlankFrame = enabled; }                    // 0x432ce0
    void BlankFrame();                                                            // 0x432cf0
    void SlotF0() {}                                                             // 0x432d40
    void SlotF4() {}                                                             // 0x432d50
    void SlotF8() {}                                                             // 0x432d60
    void SlotFC() {}                                                             // 0x432d70

    ID3DVertexSheet* mVertices = nullptr;                                         // +0x0c
    ID3DIndexSheet* mIndices = nullptr;                                           // +0x10
    bool mBlankFrame = false;
    bool mReady = false;
    ID3DDeviceClient* mClient = nullptr;
    bool mCursorVisible = true;
    bool mPaintBackground = true;
    bool mSoftwareVP = forceSoftwareVP || forceDebug;
    bool mDebug = forceDebug;
    bool mInScene = false;
    std::unique_ptr<D3DDeviceServices> mResources;                                // +0x24
    std::unique_ptr<D3DShaderLibrary> mShaders;                                  // +0x234
    std::array<Color,2> mColors;                                                 // +0x238
    std::array<Depth,2> mDepths;                                                 // +0x248
    Color mColor;                                                               // +0x258
    Depth mDepth;
    Color mDefaultColor;                                                        // +0x268
    Depth mDefaultDepth;
    gpg::gal::CursorContext mCursor;                                             // +0x27c
private:
    void CountPresent();
    void AttachHeads(gpg::gal::Renderer&, unsigned count);
    void ReleaseHeads(unsigned count);
};

} // namespace Moho
