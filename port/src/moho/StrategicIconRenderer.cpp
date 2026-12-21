#include "StrategicIconRenderer.h"
#include "PrimBatcher.h"
#include "StrategicIconLoader.h"
#include "UserFrame.h"

namespace Moho::draw {
namespace {
class IconSubmission final : public StrategicIconPassTarget,public StrategicIconTarget {
    PrimBatcher& batch;
public:
    bool ready=false;
    explicit IconSubmission(PrimBatcher& b) : batch(b) {}
    PrimitiveBatch& Queue() override { return batch; }
    void Select(const char* name) override {
        batch.Select(name);
        ready=batch.Programs().Program()>=0;
    }
    void Emit(const StrategicIconView& view,const StrategicIcon& icon) override {
        if (ready) EmitStrategicIcon(*this,view,icon);
    }
    void BindIcon(const IconTexture& texture) override { batch.SetTexture(texture); }
    PrimitiveBatch& IconBatch() override { return batch; }
};
} // namespace

StrategicIconRenderer::StrategicIconRenderer(BatchTextureCache& textures,
                                             const LuaObject& colors,lua_State* ui)
    : mState(textures,colors) {
    LoadGenericIcons(mState.icons,textures,ui);
    LoadStatusIcons(mState.icons,textures,ui);
}

bool StrategicIconRenderer::Draw(PrimBatcher& batch,UserFrameReceiver& frame,
                                 const UserOrderContext& orders,const StrategicIconFrame& view,
                                 const StrategicIconSettings& settings) {
    IconSubmission target(batch);
    mCount=DrawStrategicIcons(target,mState,frame,orders,view,frame.Visible(view.camera),settings);
    return target.ready;
}
} // namespace Moho::draw
