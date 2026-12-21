#include "../src/moho/MiniMap.h"
#include "../src/moho/MiniMapDraw.h"
#include "../src/moho/STIMap.h"
#include "minimap_fixture.h"

namespace minimap {
using namespace Moho;
using namespace Moho::draw;
class Recorder final : public PrimitiveBatch, public mini::OutlineTarget {
    void Submit() override {
        Trace(mView,mProjection,Topology(),Vertices().data(),unsigned(Vertices().size()),
              Indices().data(),unsigned(Indices().size()));
    }
    PrimitiveBatch& Queue() override { return *this; }
    void Bind(const char* name,unsigned color) override {
        std::printf("%s\nsolid %08x\n",name,color);
    }
};
void Draw(const Scene& s,const Camera& inset,const Camera& main) {
    Recorder b;
    mini::Layout layout(s.playable,s.width,s.height,s.bounds);
    if (s.fog && !s.observer) {
        layout.Screen(b,float(s.screenX),float(s.screenY));
        std::puts("TMinimapFog");
        layout.Layer(b);
    }
    if (!s.other && !s.hide) mini::DrawOutline(b,inset,&main,s.focus,!s.head);
}
void Click() {
    STIMap map(320,240);
    if (!map.SetPlayableArea({10,15,310,215})) std::abort();
    gpg::Rect2f bounds{5,9,197,201};
    auto q=MiniMap::Content(map,bounds);
    auto p=MiniMap::WorldAt(map,bounds,{101,105});
    auto edge=MiniMap::WorldAt(map,bounds,{-1,310});
    if (q.x0!=5 || q.y0!=41 || q.x1!=197 || q.y1!=169 ||
        p.x!=160 || p.y!=115 || edge.x!=10 || edge.y!=215) std::abort();
}
} // namespace minimap

int main(int argc,char** argv) {
    minimap::Click();
    return minimap::Run<Moho::draw::Camera>(argc>1 ? std::atoi(argv[1]) : 512,minimap::Draw);
}
