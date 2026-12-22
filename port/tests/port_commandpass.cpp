#include "worldview_native.h"
#include "commandpass_fixture.h"
#include "../src/moho/CommandGraphTarget.h"
#include "../src/moho/CommandStyles.h"
#include "../src/moho/SpatialTree.h"
#include "../src/moho/Camera.h"
#include "../src/moho/GlyphRenderer.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/PrimitiveBatch.h"

namespace worldselect {
struct Render : PrimitiveBatch,IGlyphRenderer,draw::CommandGraphTarget {
    float descent=0;
    GraphLines::Texture line{reinterpret_cast<ID3DTextureSheet*>(1),[](auto*){}};
    std::shared_ptr<CD3DBatchTexture> icon=BatchTextureCache::Get().Solid(0xffabcdef);
    PrimitiveBatch& Queue() override { return *this; }
    IGlyphRenderer& Glyphs() override { return *this; }
    void Select(const char* name) override { worldselect::Text(name); }
    void Sheet(const GraphLines::Texture& tex) override {
        if (tex!=line) std::abort();
        Show(1);
    }
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& tex) override {
        if (tex!=icon) std::abort();
        Show(2);
    }
    void White() override { Show(3); }
    float Descent(const CD3DFont&) const override { return descent; }
    void Text(CD3DFont&,const CommandLabel& label) override {
        worldselect::Text(label.text.c_str());
        Show(floats::Bits(label.x));Show(floats::Bits(label.y));
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,const TextureVertex& c,
                  const TextureVertex& d) override { PrimitiveBatch::DrawQuad(a,b,c,d); }
    void Matrices() { MatrixBits(mView);MatrixBits(mProjection); }
    void Submit() override {
        Matrices();
        DrawResult(U(mVertices.size()),U(mIndices.size()),mVertices.data(),mIndices.data());
    }
};
struct PassDriver : Native {
    using Native::Native;
    void Draw(const PassPlan& p) {
        auto& a=p.label;
        ScriptState ui;
        auto* L=view.lua=ui.Get();
        if (ui.Run(passScript,"@pass") || ui.Run(p.Options(),"@options")) std::abort();
        SpatialTree scene;
        scene.Resize(side,side);
        SpatialTreeEntry entries[3];
        for (U i=0;i<3;++i) {
            auto point=units[i].mPosition;
            entries[i].Attach(scene,units+i,0x100,{{point.x,0,point.z},{point.x+1,3,point.z+1}});
        }
        commands[0]->AddUnit(3,units[a.member]);
        if (a.cursor<3) orders.cursorTarget.Set(units+a.cursor);
        draw::Camera camera;
        std::memcpy(camera.matrices.view.row,p.view,64);
        std::memcpy(camera.matrices.projection.row,p.projection,64);
        std::memcpy(camera.matrices.viewProjection.row,p.matrix,64);
        camera.scaled=camera.pixel={p.pixel[0],p.pixel[1],p.pixel[2],p.pixel[3]};
        camera.origin={p.viewport[0],p.viewport[1]};
        camera.size={p.viewport[2],p.viewport[3]};
        Render batch;
        batch.descent=a.descent;
        WorldOrderServices services;
        {
            UICommandGraph graph(orders,world,services);
            graph.scene=&scene;
            graph.Initialize({[&](const char* name) {
                if (std::strcmp(name,"line")) std::abort();
                return batch.line;
            },[&](const char* name) {
                if (std::strcmp(name,"node")) std::abort();
                return batch.icon;
            }},a.now,a.hover);
            if (auto* node=graph.Find(*commands[0])) node->arrival=a.when;
            graph.Draw(batch,camera,a.tick,a.fraction,a.now,a.hover);
            batch.Matrices();
            if (!batch.Empty()) std::abort();
        }
        if (lua_gettop(L)) std::abort();
        lua_getglobal(L,"result");
        Text(lua_tostring(L,-1));
        lua_pop(L,1);
        view.lua=nullptr;
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::queueRecords);
    catalog.Publish();
    worldselect::PassCases<worldselect::PassDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
