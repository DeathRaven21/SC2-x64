#include "../src/moho/UIControl.h"
#include "uicontrol_fixture.h"

namespace uicontrol {
using namespace Moho::ui;
struct Scene {
    Control node[n];
    std::vector<Control*> controls;
    int Id(Control* p) const { return p?int(p-node):-1; }
    void Init(int i,Box b,const int* e) {
        auto& a=node[i];
        a.name=names[i];
        a.rect={b.l,b.t,b.r,b.b};
        a.layout={{e[0],e[1]},{e[2],e[3]},{e[4],e[5]},{e[6],e[7]},
                  {e[8],e[9]},{e[10],e[11]},e[12],e[13]};
        controls.push_back(&a);
    }
    void Arrange(int w,int h,const Box* v) {
        gpg::Rect2i r{};
        if (v) r={v->l,v->t,v->r,v->b};
        node[0].Arrange(w,h,v?&r:nullptr);
    }
    void Set(int i,Box r,bool move) { node[i].SetRect({r.l,r.t,r.r,r.b},move); }
    void Parent(int i,int p) { node[i].SetParent(p<0?nullptr:&node[p]); }
    void Add(int i,int child) { node[i].AddChild(&node[child]); }
    void Remove(int i,int child) { node[i].RemoveChild(&node[child]); }
    void Show(int i,bool show,bool) { node[i].SetVisible(show); }
    void Rotate(int i,float f) { node[i].SetRotation(f); }
    int Owner(int i) const { return Id(node[i].parent); }
    U Rotation(int i) const { return Bits(node[i].rotation); }
    Box Rect(int i) const { auto r=node[i].rect; return {r.x0,r.y0,r.x1,r.y1}; }
    int Hit(int i,int x,int y) const { return node[i].Hit(x,y); }
    int Visible(int i) const { return node[i].visible; }
    int Find(const char* s) const { return Id(FindControl(controls,s)); }
    void Children(int i) const {
        for (auto* p:node[i].children) std::printf(":%d",Id(p));
    }
};
} // namespace uicontrol

int main(int argc,char** argv) {
    return uicontrol::Run<uicontrol::Scene>(argc>1?std::atoi(argv[1]):2048);
}
