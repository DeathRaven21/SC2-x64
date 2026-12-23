#pragma once
#include "UIScene.h"
#include <functional>
#include <memory>

struct lua_State;
namespace Moho {
struct ID3DDeviceResources;
class PrimBatcher;
namespace ui {
class SceneDisplay;
struct ListBox;
struct SceneLabel;

// Shared by the PC scenes of one player. The font handles are private to
// this process and are released after their glyph caches.
class ScenePainter {
    struct Graphics;
    std::unique_ptr<Graphics> g;
public:
    explicit ScenePainter(ID3DDeviceResources&);
    ~ScenePainter();
    ScenePainter(const ScenePainter&)=delete;
    ScenePainter& operator=(const ScenePainter&)=delete;
    bool Initialize(lua_State*);
    bool Load(Scene&,lua_State*,const char* name,int w,int h);
    bool PrepareLayers(Scene&,lua_State*);
    bool Prepare(Element&);
    // List metrics borrow the painter's font cache until the painter dies.
    bool PrepareList(ListBox&);
    bool Prepare(const Element&);
    unsigned Color(const char* name,unsigned fallback) const;
    const std::string& Error() const;
    struct State {
        int width,height;
        const Element* hover=nullptr;
        const Element* pressed=nullptr;
        // A live camera or other custom surface can occupy an image slot.
        std::function<bool(const Element&)> surface;
        std::function<ListBox*(const Element&)> list={};
    };
    bool Draw(PrimBatcher&,const SceneDisplay&,unsigned head,const State&);
    bool Draw(PrimBatcher&,const Scene&,const State&);
    // A scrolling dialogue keeps its own elapsed time, line breaks and
    // speed between frames. Other labels use their ordinary scene layout.
    bool Layout(const Element&,SceneLabel&,bool truncate=false) const;
    bool Draw(PrimBatcher&,const Scene&,const State&,const Element*,const SceneLabel*);
    bool Draw(PrimBatcher&,const std::vector<Element>&,const State&);
    void Wrap(Element& label,unsigned maxLines) const;
    float LineHeight(const std::string& font) const;
    float Width(const std::string& font,const char* text) const;
    unsigned Images() const;
    unsigned Labels() const;
};
} // namespace ui
} // namespace Moho
