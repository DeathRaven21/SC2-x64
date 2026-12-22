#include "../src/moho/UISceneNavigation.h"
#include "scenecontrols_fixture.h"

namespace scenecontrols {
using namespace Moho::ui;
struct Native {
    Element node[count];
    std::vector<Element*> layers;
    void Init(int j,const Item& data) {
        auto& e=node[j];
        e.name=names[j];
        e.rect={data.x,data.y,data.x+data.w,data.y+data.h};
        e.kind=Kind(data.kind);
        e.visible=data.visible;e.secondary=data.secondary;
        e.skipHit=data.skip;e.enabled=data.enabled;
        if (parent[j]>=0) e.SetParent(node+parent[j]);
        layers.push_back(&e);
    }
    int Move(int from,U filter,int dx,int dy,float degrees,int align,bool direct) {
        auto* found=Navigate(from<0?nullptr:node+from,filter,dx,dy,degrees,align,direct);
        return found?int(found-node):-1;
    }
    void Place(int tip,int target,const View& v,bool below,int align) {
        PlaceTooltip(node[tip],node[target],{v.left,v.top,v.right,v.bottom},below,align);
    }
    void Set(const char* key,bool visible) { SetVisibleByName(layers,key,visible); }
    void Read() {
        for (auto& e:node) {
            auto r=e.rect;
            std::printf(" %d/%d/%d/%d/%d",r.x0,r.y0,r.x1,r.y1,int(e.visible));
        }
    }
};
} // namespace scenecontrols
int main(int argc,char** argv) { return scenecontrols::Run<scenecontrols::Native>(argc,argv); }
