#include "debugrender_fixture.h"
#include "../src/moho/CountedObject.h"
#include "../src/moho/DebugRender.h"
#include "../src/moho/PrimitiveBatch.h"

namespace debugdraw {
using namespace Moho::draw;

struct Batch final:Moho::PrimitiveBatch {
    void Select(const char* name) { debugdraw::Select(name); }
    void SetTexture(U color) { Solid(color); }
    void Submit() override {
        geometry::Trace(mTopology,mVertices.data(),unsigned(mVertices.size()),mIndices.data(),
                        unsigned(mIndices.size()),&mView,&mProjection,mTransformsChanged);
    }
    void Finish() { floats::Print(mView); floats::Print(mProjection); std::puts(""); }
};
struct Face final:Moho::CountedObject {
    int height;
    explicit Face(int h):height(h) {}
    void Draw(const char* text,Batch&,Vec p,Vec x,Vec y,U color,float limit) {
        Text(height,text,p,x,y,color,limit);
    }
};

void Render(const Scene& s) {
    DebugDraw q;
    for (unsigned i=0;i<s.lines;++i)
        q.lines.push_back({s.v[i],s.v[(i+1)%4],s.colors[i],s.colors[(i+1)%4]});
    for (unsigned i=0;i<s.labels;++i)
        q.labels.push_back({s.v[i],s.text[i],s.fonts[i],s.colors[i]});
    for (unsigned i=0;i<s.world;++i)
        q.worldText.push_back({s.v[i],s.v[1],s.v[2],s.text[i],s.fonts[i],s.colors[i]});
    for (unsigned i=0;i<s.screen;++i)
        q.screenText.push_back({{s.v[i].x,s.v[i].y},s.text[i],s.fonts[i],s.colors[i]});
    for (unsigned i=0;i<s.quads;++i)
        q.quads.push_back({{s.v[0],s.v[1],s.v[2],s.v[3]},s.colors[i]});
    Batch batch;
    RenderDebugDraw(q,batch,{s.projection,s.view,s.combined},s.width,s.height,
        [](U color) { return color; },
        [](int height,const char* face) {
            Font(height,face);
            return Moho::CountedPtr<Face>(new Face(height));
        });
    batch.Finish();
}
}
int main(int argc,char** argv) { return debugdraw::Scenes(argc,argv); }
