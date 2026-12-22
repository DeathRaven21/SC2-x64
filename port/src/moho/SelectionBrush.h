#pragma once
#include "BatchCache.h"
#include "Camera.h"
#include "SceneRender.h"
#include "ScmResource.h"
#include "SelectionPass.h"
#include "UserFrame.h"

namespace Moho::draw {

// A single viewport pass borrows the batch and interpolation caches. Keep the
// texture alive from lookup until the last bind that uses it.
template<class Batch,class LoadTexture>
class SelectionBrush final : public SelectionTarget {
    using Records=std::map<unsigned,UserFrameReceiver::Record>;
    Batch& batch;
    LoadTexture lookup;
    const Records& records;
    SelectionPass& pass;
    lua_State* state;
    const Camera* camera=nullptr;
    std::shared_ptr<CD3DBatchTexture> texture;
public:
    SelectionBrush(Batch& b,LoadTexture load,const Records& r,SelectionPass& p,lua_State* L)
        : batch(b),lookup(load),records(r),pass(p),state(L) {}

    void View(const Camera& view) override {
        camera=&view;
        batch.SetView(view.matrices.view);
        batch.SetProjection(view.matrices.projection);
    }
    void Select(const char* technique) override { batch.Select(technique); }
    bool Load(const char* path) override {
        texture=lookup(path,1u);
        return bool(texture);
    }
    void Bind() override { batch.SetTexture(texture); }
    void Flush() override { batch.Flush(); }

    void Emit(const UserEntity& entity,float fraction,float scale) override {
        // 0xa0702e. The first technique has already been selected here.
        // Further highlights during this same frame see the imported style.
        if (!SceneRenderSettings::selectionLoaded && state) {
            SceneRenderSettings::selection.Load(state);
            SceneRenderSettings::selectionLoaded=true;
            pass.style=SceneRenderSettings::selection;
        }
        auto found=records.find(entity.mId.value);
        if (found==records.end() || !camera || !entity.mBlueprint) return;
        const auto& record=found->second;
        if (record.object.get()!=&entity || !record.data.mScmResource) return;
        const SelectionModel model{record.pose,record.data,record.data.mScmResource->Bounds(),
                                   *entity.mBlueprint,dynamic_cast<const UserUnit*>(&entity)!=nullptr};
        EmitSelectionBrackets(batch,*camera,pass.style.params,model,fraction,scale);
    }
};
} // namespace Moho::draw
