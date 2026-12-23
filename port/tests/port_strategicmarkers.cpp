#include "../src/moho/StrategicMarkers.h"
#include "../src/moho/StrategicSettings.h"
#include "strategicmarkers_fixture.h"

namespace strategicmarkers {
using namespace Moho;
static void Set(ui::Element& item,Geometry bounds) {
    item.rect={int(bounds[0]),int(bounds[2]),int(bounds[1]),int(bounds[3])};
    item.mUnknown18=bounds[4];item.mUnknown1C=bounds[5];
    std::memcpy(&item.rotation,&bounds[6],4);
}
static void Show(const ui::Element& item) {
    auto r=item.rect;
    Report(item.name.c_str(),item.order,item.userData,item.skipHit,item.secondary,item.visible,
           {U(r.x0),U(r.x1),U(r.y0),U(r.y1),item.mUnknown18,item.mUnknown1C,Bits(item.rotation)});
}
struct Native {
    Trial t;
    ui::Scene scene;
    ui::Element shape,count,*current=nullptr;
    StrategicMarkers markers{scene,&current};
    explicit Native(Trial t):t(t) {
        StrategicSettings::alwaysVisible=t.Visible();
        StrategicSettings::unselectedAlpha=t.Alpha();
        shape.name="cb_lrg";count.name="count_lrg";
        Set(shape,t.Bounds(false));
        Set(count,t.Bounds(true));
        for (U i=0;i<8;++i) shape.style.textures[i]=t.Texture(i);
        count.style.font=t.Font();count.style.color=t.Color();
        Check(!markers.Create(t.Id(),t.Sound(),{}));
        scene.AddLayer(shape);
        scene.AddLayer(count);
    }
    void Create() {
        auto* marker=markers.Create(t.Id(),t.Sound(),{});
        Check(marker && markers.Find(t.Id())==marker && scene.Layers().size()==4);
        Check(scene.Layers()[2]==&marker->box && scene.Layers()[3]==&marker->label);
        Check(marker->box.children.size()==1 && marker->box.children.front()==&marker->label);
        Check(marker->label.parent==&marker->box);
        current=t.Current()?&marker->box:&shape;
    }
    void Dump() {
        auto& item=*markers.Find(t.Id());
        auto& box=item.box;
        auto& text=item.label;
        Show(box);
        Box(item.width,item.height,Bits(box.style.opacity));
        for (U i=0;i<8;++i) std::printf(" %s",box.style.textures[i].c_str());
        Check(box.events.size()==2);
        for (U key:{2u,22u}) {
            auto& list=box.events.at(key);
            Check(list.size()==1);
            Action(key,list[0].name.c_str(),list[0].argument.c_str());
        }
        Show(text);
        Label(text.style.font.c_str(),text.style.color,text.style.horizontal,text.style.vertical);
    }
    void Remove() {
        markers.Remove(t.Id());
        Check(!markers.Find(t.Id()) && scene.Layers().size()==2);
        Check(scene.Layers()[0]==&shape && scene.Layers()[1]==&count);
        Check(current==(t.Current()?nullptr:&shape));
    }
};
} // namespace strategicmarkers
int main(int argc,char** argv) { return strategicmarkers::Run<strategicmarkers::Native>(argc,argv); }
