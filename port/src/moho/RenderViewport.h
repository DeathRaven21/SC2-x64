#pragma once
#include "BloomRenderer.h"
#include "D3DFont.h"
#include "D3DViewport.h"
#include "DebugDraw.h"
#include "RangeRenderer.h"
#include "SceneTargets.h"
#include "ShadowMap.h"
#include "ViewportList.h"
#include "VisionGeometry.h"

namespace gpg::gal { class Renderer; }
namespace Moho {
class BatchAtlas;
class CD3DDevice;
class PrimBatcher;
class WRenViewport;
namespace draw { class SkyDome; }

struct ShadowBuffer {
    ShadowBuffer() { layout.depth.asTexture=true; }                            // 0xa0c500
    virtual ~ShadowBuffer() { Release(); }                                    // 0xa0c550, 0xa0c570
    void Release() { color.reset();depth.reset(); }                            // 0xa0cf10
    int fidelity=-1;
    bool needsClear=true;
    draw::shadow::MapLayout layout{};
    draw::shadow::Projection matrices{};
    draw::SceneTargets::Target color;
    draw::SceneTargets::Depth depth;
};

// The window borrows the UI and active world. They can be absent during a
// device change. Resource callbacks expose the same device used by the view.
struct RenderViewportHost : draw::ViewportList::Host {
    struct Decals {
        virtual ~Decals()=default;
        virtual void Prepare()=0;
        virtual void ReleaseTargets()=0;
    };
    struct World {
        const STIMap* map=nullptr;
        draw::SkyDome* sky=nullptr;
        Decals* decals=nullptr;
    };
    virtual World GetWorld() const { return {}; }
    virtual bool HasUI() const { return false; }
    virtual void SetFrameSize(unsigned,unsigned,unsigned) {}
    virtual void SetDisplaySize(unsigned width,unsigned height);
    virtual void DrawMiniMap(WRenViewport&)=0;

    virtual CD3DDevice& Device();
    virtual gpg::gal::Renderer& Renderer();
    virtual ID3DDeviceResources& Resources();
    virtual ShaderBindings& Shaders();
    virtual WindowSize HeadSize(unsigned head);
    virtual CD3DFont::Ptr GetFont(int height,const char* face);
    virtual void InitializeRanges(RangeRenderer&);
    virtual void InitializeVision(draw::VisionGeometry&);
    virtual void InitializeBloom(draw::BloomRenderer&,unsigned head,unsigned width,unsigned height);
    virtual void ResetMeshes(bool final);
    void ResetCounters() override;
};

class WRenViewport final : public WD3DViewport {
public:
    WRenViewport(std::unique_ptr<D3DWindowHost>,WindowHost*,const char* name,
                 WindowSize,bool dual,RenderViewportHost&);                    // 0x9ff320
    ~WRenViewport() override;                                                  // 0x9ff530, 0x9ff5e0
    static std::unique_ptr<WRenViewport> Create(std::unique_ptr<D3DWindowHost>,WindowHost*,
                  const char* name,WindowSize,bool dual,RenderViewportHost&);  // 0xa04e40
    static WRenViewport* Get() { return active; }                              // 0xa04e30
    static void Set(WRenViewport* view) { active=view; }                       // 0xa04ec0

    void OnDeviceCreated(bool initial) override;                               // 0x9ff7c0
    void Render() override { views.Render(host,targets); }                     // 0xa00580
    void Slot214() override { host.DrawMiniMap(*this); }                       // 0xa00830
    void OnDeviceLost(bool final) override;                                    // 0x9ffef0
    PrimitiveBatch* GetPrimitiveBatch() const override;                         // 0x9ff270

    struct MouseEntry {
        enum Event { EnterWindow, LeaveWindow };
        int first,last;
        Event event;
        void Dispatch(HWND (WINAPI* focus)(HWND)=::SetFocus) const;           // 0x9ff280, 0x9ff2b0
    };
    struct MouseTable {
        const EventEntry* base;
        MouseEntry entries[2];
    };
    static const MouseTable& GetMouseEventTable();                            // 0x9ff310

    RenderViewportHost& host;
    draw::DebugDraw debug;                                                     // +0x128
    const bool dual;                                                           // +0x194
    int waterQuality=-1;                                                       // +0x19c
    RangeRenderer ranges;                                                      // +0x1a0
    draw::VisionGeometry vision;                                               // +0x314
    std::array<draw::BloomRenderer,2> bloom;                                    // +0x3c0
    ShadowBuffer shadow;                                                       // +0xaf0
    draw::ViewportIndicators* currentView=nullptr;                              // +0xc6c
    draw::ViewportList views;                                                  // +0xc70
    std::shared_ptr<BatchAtlas> atlas;                                         // +0xc80
    std::shared_ptr<PrimBatcher> batch;                                        // +0xc88
    draw::SceneTargets targets;                                                // +0xc90
    const draw::Camera* currentCamera=nullptr;                                 // +0xce0
    CD3DFont::Ptr font;                                                        // +0xce4
private:
    static inline WRenViewport* active=nullptr;                                // 0x18ca588
};
} // namespace Moho
