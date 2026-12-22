#include "../src/moho/SceneTargets.h"
#include "scenetargets_fixture.h"

namespace targettest {
using namespace Moho;
using namespace gpg::gal;
struct Target final : RenderTarget {
    Trace& trace;
    U tag;
    Target(Trace& t,U n,const RenderTargetContext& spec) : RenderTarget(spec),trace(t),tag(n) {}
    ~Target() override { trace.Release(tag); }
    void Bind(U) override { Check(false); }
    void* GetDC() const override { return nullptr; }
};
struct Native {
    Trace trace;
    draw::SceneTargets targets;
    draw::SceneMapBinding binding;
    std::unique_ptr<STIMap> map;
    explicit Native(bool dual) : targets(dual) {}
    draw::SceneTargets::Target CreateRenderTarget(const RenderTargetContext& spec) {
        U tag=trace.Create(spec.width,spec.height,spec.format,spec.asTexture,
                           spec.sampleType,spec.sampleQuality,spec.option1c);
        return tag ? std::make_shared<Target>(trace,tag,spec):nullptr;
    }
    void Set(bool active,U mode,U w,U h) {
        auto next=mode==2 ? std::make_unique<STIMap>(w,h):nullptr;
        binding.SetMap(*this,active?&targets:nullptr,next.get());
        map=std::move(next);
        Check(binding.map==map.get());
    }
    void Allocate(int w,int h) { targets.AllocateVisibility(*this,w,h); }
    void Release() { targets.ReleaseVisibility(); }
    void State() {
        for (auto* list:{&targets.temporary,&targets.visibility})
            for (auto& t:*list) {
                if (t) Check(t.use_count()==1);
                std::printf(" %u",t?static_cast<Target&>(*t).tag:0);
            }
    }
};
} // namespace targettest
int main(int argc,char** argv) {
    return targettest::Cases<targettest::Native>(argc,argv);
}
