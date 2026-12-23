#pragma once
#include "UIControl.h"
#include "UISceneImage.h"
#include "UISceneEditStorage.h"
#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <functional>
#include <cstdint>

namespace gpg { class Bdf; }
namespace Moho { struct MauiEvent; }
namespace Moho::ui {

// Table numbers in the packaged .win.bdf scene. Other widget kinds share
// the common control record and can participate in layout and picking.
enum class Kind : unsigned {
    Image=0, Group=1, Radial=2, RadioGroup=3, Toggle=4, Label=5, Button=6, List=7, Scroll=8,
    Movie=9, Edit=10, Slider=11, Frame=12, Frame9=13, Bar=14, Checkbox=15, Menu=16
};
// 0xb14bf0: use the low byte of the x87 integer conversion even outside
// the normal opacity interval. Only the three color channels are retained.
inline unsigned SceneTint(unsigned color,float opacity) {
    double product=-255.*opacity;
    unsigned alpha=product>=-0x1p63 && product<0x1p63?unsigned(std::int64_t(product)):0;
    return (color&0xffffffu)-(alpha<<24);
}
struct Action { std::string name,argument; };
struct Element;
using ActionSink=std::function<bool(Element&,const MauiEvent&,const char*,const char*)>;
struct Element : Control {
    Kind kind{};
    unsigned id=0;
    int order=0;
    int selectionIndex=0; // signed controller row from the packed widget definition
    bool skipHit=false,secondary=false,enabled=true,checked=false;
    int userData=0; // mutable per-control index, independent of the BDF record
    int radioSelection=-1,buttonState=0;
    bool buttonPressed=false;
    std::uint32_t mUnknown18=0,mUnknown1C=0; // two packed words between bounds and rotation
    bool Scrollable(int axis) const {                                         // 0xb0f800
        return !axis && (kind==Kind::Label || kind==Kind::List);
    }
    unsigned ToggleTexture(unsigned state) const {                               // 0xb1f590
        return enabled?(checked?3u:0u)+state:7u-unsigned(checked);
    }
    std::string tooltip;
    std::map<int,std::vector<Action>> events;
    void AddActions(int,std::vector<Action>);                                  // 0xb11d70
    bool Dispatch(const MauiEvent&,const ActionSink&);                          // 0xb11cf0

    struct Style {
        std::array<std::string,9> textures;
        gpg::Rect2f uv{0,0,1,1};
        float opacity=1;
        std::uint32_t color=0xffffffff;
        std::string font,text;
        int horizontal=0,vertical=0;
        bool shadow=false,localize=false,barAdjustUV=false,movieLoop=false;
        bool radioAnimate=false,wrap=false,barInteractive=false;
        int radioAxis=0,barDirection=1;
        float fill=0,barStep=10;
        SceneImage image;
        SceneWidgetStorage widget;
        struct ListStyle {
            bool selection=false,hover=false;
            unsigned background=0,selectedColor=0xffffffffu,selectedBackground=0;
            unsigned hoverColor=0xffffffffu,hoverBackground=0;
        } list;
    } style;
};

using LayerList=std::vector<Element*>;
void InsertLayer(LayerList&,std::size_t,Element*);                             // 0xb12f60
void OrderLayers(LayerList&,int budget);                                       // 0xb21be0

// Nodes loaded from the packed scene stay valid until a successful reload.
// Dynamic controls are borrowed from the menu until RemoveLayer releases them.
class Scene {
    std::vector<Element> elements;
    LayerList layers;
public:
    Scene()=default;
    Scene(Scene&&)=default;
    Scene& operator=(Scene&&)=default;
    int width=0,height=0;
    bool visible=true,active=true;
    const auto& Layers() const { return layers; }
    void AddLayer(Element&);                                                     // 0xb210f0
    void RaiseLayer(Element*);                                                   // 0xb21160
    void DetachLayer(Element* element) {                                         // 0xbfb400
        auto it=std::find(layers.begin(),layers.end(),element);
        if (it!=layers.end()) layers.erase(it);
    }
    void RemoveLayer(std::unique_ptr<Element>&);                                 // 0xb211f0

    // Load the control tables in file order, attach children, then sort by
    // screen order and lay out at the requested dimensions (0 = design size).
    bool Load(const gpg::Bdf&,int w=0,int h=0,const gpg::Rect2i* viewport=nullptr);
    void Arrange(int w,int h,const gpg::Rect2i* viewport=nullptr);              // 0xb21240
    Element* Find(unsigned id) const;                                         // 0xb210c0
    Element* Find(const char* name) const;
    Element* Pick(int x,int y,bool includeSecondary=false) const;              // 0xb212a0
    template<class Visitor> void Draw(Visitor&& draw) const {                   // 0xb20f80
        if (visible) for (Element* e:layers) if (e->visible) draw(*e);
    }
};

// Scenes are ordered back to front. The returned element is borrowed until
// the owning scene is reloaded or destroyed.
Element* PickSceneControl(const std::vector<Scene*>& scenes,int x,int y,
                          bool includeSecondary);                               // 0xb277b0
} // namespace Moho::ui
