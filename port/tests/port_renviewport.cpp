#include "renviewport_native.h"

namespace renview {
template<class T> static void Assign(std::shared_ptr<T>& p,U tag) {
    p.reset(static_cast<T*>(nullptr),[tag](T*) { Released(tag); });
}
struct Native : Host {
    void Describe() {
        const auto& v=*view;
        Check(!v.mAttachment && !v.currentView && !v.currentCamera && !v.font);
        Check(v.views.Entries().empty() && !v.batch && !v.atlas);
        auto& layout=v.shadow.layout;
        auto& q=layout.quality;
        Check(!q.nearSpan && !q.farSpan && !q.bias && !q.slope);
        for (unsigned i=0;i<2;++i)
            Check(!v.targets.refraction[i] && !v.targets.depth[i] && !v.targets.linearDepth[i] &&
                  !v.targets.temporary[i] && !v.targets.visibility[i]);
        renview::Describe(v.dual,v.targets.heads,v.waterQuality,v.shadow.fidelity,v.shadow.needsClear,
                         layout.stencil,layout.depth.asTexture,q.size,bool(v.GetPrimitiveBatch()));
    }
    void Place(U k,U tag) {
        auto& t=view->targets;
        switch (k/2) {
        case 0: if (k) Assign(view->shadow.depth,tag);else Assign(view->shadow.color,tag); break;
        case 1: Assign(t.refraction[k%2],tag); break;
        case 2: Assign(t.depth[k%2],tag); break;
        case 3: Assign(t.linearDepth[k%2],tag); break;
        case 4: Assign(t.temporary[k%2],tag); break;
        case 5: Assign(t.visibility[k%2],tag); break;
        }
    }
    void Batches() {
        auto& v=*view;
        v.atlas.reset(new BatchAtlas(device),[](BatchAtlas* p) { delete p; Released(1); });
        v.batch.reset(new PrimBatcher(device,*v.atlas,shaders),[](PrimBatcher* p) { delete p; Released(2); });
        Check(v.GetPrimitiveBatch() && v.GetPrimitiveBatch()==v.batch.get());
        Check(v.atlas.use_count()==1 && v.batch.use_count()==1);
    }
    void ClearShadow() { view->shadow.Release(); }
    void ClearBatches() {
        view->batch.reset();
        view->atlas.reset();
        Check(!view->GetPrimitiveBatch());
    }
    void Destroy(U i) {
        if (i&2) WRenViewport::Set(nullptr);
        view.reset();
        Check(!WRenViewport::Get());
    }
    template<class T> void Release(U tag) {
        std::shared_ptr<T> p;
        Assign(p,tag);
        std::weak_ptr<T> weak=p;
        p.reset();
        Check(weak.expired());
        weak.reset();
        Assign(p,tag);
    }
    void Owners(U) {
        Release<BatchAtlas>(1);
        Release<PrimBatcher>(2);
        ShadowBuffer shadow;
        std::shared_ptr<void> q;
        Assign(q,15);
        q.reset();
        Check(!q.use_count());
    }
};
} // namespace renview
int main(int argc,char** argv) {
    return renview::Cases<renview::Native>(argc,argv);
}
