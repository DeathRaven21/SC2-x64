#pragma once
#include "PostGameReport.h"
#include "UISceneDraw.h"
#include <map>

namespace Moho::ui {

// Local PC skirmish, using the shared frontend painter. The owner handles
// returning to setup or saving a replay after accepting the action.
class PostGameView {
public:
    enum class Action { None,QuitToMenu,SaveReplay };
    enum class Tab { Summary,Units,Resources,Research };
    PostGameView(lua_State* L,ScenePainter& paint) : state(L),painter(paint) {}
    bool Load(int w,int h);
    bool Open(const PostGameReport&,bool allowReplay=false);
    void Close() { shown=false; }
    bool Visible() const { return shown; }
    bool Draw(PrimBatcher&,int x,int y,bool down);
    Action Click(int x,int y);
    void Select(Tab);
    Tab Section() const { return section; }
    const Element* Find(const std::string& key) const { return scene.Find(key.c_str()); }
    const std::string& Error() const { return error.empty()?painter.Error():error; }
private:
    lua_State* state;
    ScenePainter& painter;
    Scene scene;
    int width=0,height=0;
    bool shown=false;
    Tab section=Tab::Summary;
    unsigned winners=0,losers=0;
    std::string error;
    std::map<std::string,std::string> words;
    std::map<std::pair<int,unsigned>,std::string> flags;
    std::map<Element*,unsigned> defaults;

    Element& At(const std::string& key) const;
    const Element* Hit(int x,int y) const;
    void Tables();
    void Image(const std::string&,const std::string&);
    void Row(const PostGameReport::Player&,const std::string& prefix);
};
} // namespace Moho::ui
