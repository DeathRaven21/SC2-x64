#include "worldclick_native.h"
#include "worlddraw_fixture.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/Camera.h"
#include "../src/moho/GlyphRenderer.h"
#include "../src/moho/PrimitiveBatch.h"
#include "../src/moho/SelectionBox.h"
#include "../src/moho/WorldViewGestures.h"

namespace dragdraw {
using namespace Moho;
struct Batch final : IGlyphRenderer, PrimitiveBatch {
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) override {
        auto solid=std::dynamic_pointer_cast<CD3DSolidBatchTexture>(texture);
        std::printf("%08x@%u ",solid->Color(),unsigned(mVertices.size()));
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,
                  const TextureVertex& c,const TextureVertex& d) override {
        PrimitiveBatch::DrawQuad(a,b,c,d);
    }
    void Submit() override { std::abort(); }
    void Trace() {
        geometry::Trace(mTopology,mVertices.data(),unsigned(mVertices.size()),mIndices.data(),
                        unsigned(mIndices.size()),&mView,&mProjection,mTransformsChanged);
    }
};
} // namespace dragdraw

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        using namespace Moho;
        MainThreadDispatcher().RegisterCurrentThread();
        auto& console=Console::Get();
        auto* command=console.Find("ui_DragSelectColor");
        worldselect::VerifyInput(command);
        std::printf("%s %s %08x\n",command->Name(),command->Help(),DragSelectColor);
        worldselect::Data grids;
        grids.Apply(0);
        worldselect::Click d(grids,rules);
        d.tree.Resize(256,256);
        draw::Camera cam;
        cam.SetViewport({0,0},{800,600});
        d.input.selection.scene=&d.tree;
        d.input.selection.camera=&cam;
        dragdraw::Run(n,[&](const char* s){ console.Execute(s); },[&](const dragdraw::Stroke& s) {
            d.point.feedback={s.x0,s.y0,0};
            MauiEvent event;
            event.type=MET_ButtonPress;event.keyCode=1;
            d.input.BeginSelection(event,d.point);
            event.type=MET_MouseMotion;event.x=s.x1;event.y=s.y1;
            worldselect::VerifyInput(d.input.Handle(event,d.point));
            dragdraw::Batch batch;
            WorldViewGestures gestures{d.input};
            gestures.Draw(batch);
            gestures.Cancel();
            gestures.Draw(batch);
            batch.Trace();
        });
    });
}
