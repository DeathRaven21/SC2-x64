#include "cd3d_probe.h"
#include "../src/moho/RenderViewport.h"
#include "../src/moho/SceneRender.h"
#include "viewportfocus_fixture.h"

namespace viewportfocus {
using namespace Moho;
namespace gal=gpg::gal;
struct Backend final : device_test::RendererProbe {
    const gal::DeviceContext& GetContext() const override {
        std::putchar('C');
        return c;
    }
};
struct Native {
    Native() {
        const auto& table=WRenViewport::GetMouseEventTable();
        Ensure(&table==&WRenViewport::GetMouseEventTable());
        Ensure(table.base==WD3DViewport::GetEventTable());
    }
    ~Native() { gal::Device::Destroy(); }
    void Setup(const Trial& t) {
        draw::SceneRenderSettings::mouseAutoFocus=t.enabled;
        if (!t.device) { gal::Device::Destroy(); return; }
        gal::DeviceContext c(gal::DeviceContext::D3D9);
        c.heads.resize(t.heads);
        for (U i=0;i<t.heads;++i) {
            c.heads[i].focusWindow=reinterpret_cast<void*>(std::uintptr_t(i+100));
            c.heads[i].deviceWindow=reinterpret_cast<void*>(std::uintptr_t(t.Window(i)));
        }
        gal::Device::Create<Backend,Backend>(c);
    }
    void Send(U i) {
        const auto& entry=WRenViewport::GetMouseEventTable().entries[i];
        floats::Print(entry.first); floats::Print(entry.last); floats::Print(U(entry.event));
        entry.Dispatch(Focus);
    }
};
} // namespace viewportfocus
int main(int argc,char** argv) {
    return viewportfocus::Run<viewportfocus::Native>(argc,argv);
}