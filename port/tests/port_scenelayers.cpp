#include "scenelayers_fixture.h"
#include "../src/moho/UIScene.h"
#include "../src/moho/SimVectorCount.h"

namespace scenelayers {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    std::unique_ptr<Element> widgets[maxSize+1];
    Scene scene;
    LayerList extra;
    static void Setup() {}
    Element* Widget(U i) {
        if (!widgets[i]) {
            widgets[i]=std::make_unique<Element>();
            widgets[i]->id=i;
        }
        return widgets[i].get();
    }
    void Set(U j,int order) { Widget(j)->order=order; }
    void Add(U j) { scene.AddLayer(*Widget(j)); }
    void Raise(U j) { scene.RaiseLayer(Widget(j)); }
    void Remove(U j) {
        if (j!=maxSize) Widget(j);
        scene.RemoveLayer(widgets[j]);
        Check(!widgets[j]);
    }
    void Append(U n) {
        Check(extra.empty());
        for (U i=0;i<n;++i) InsertLayer(extra,extra.size(),Widget(i));
        Count(U(extra.size()),U(extra.capacity()));
        for (auto* e:extra) Id(e->id);
        extra.clear();
    }
    void Reorder(int budget,U seed) {
        for (Element* element:scene.Layers())
            InsertLayer(extra,seed%(extra.size()+1),element);
        OrderLayers(extra,budget);
        Count(U(extra.size()),U(extra.capacity()));
        for (auto* e:extra) Id(e->id);
        extra.clear();
    }
    void Trace() {
        Count(U(scene.Layers().size()),U(scene.Layers().capacity()));
        for (auto* e:scene.Layers()) Id(e->id);
    }
    static void Limits() {
        try { SimVectorAppendCapacity<4>(0x3fffffff);std::abort(); }
        catch (const std::length_error& e) { std::puts(e.what()); }
    }
};
} // namespace scenelayers

int main(int argc,char** argv) { return scenelayers::Run<scenelayers::Native>(argc,argv); }