#pragma once
#include "UISceneBindings.h"

namespace Moho::ui {
class SceneStack;
struct SceneEntry;

struct SceneScroll {
    using Range=std::array<float,4>;
    enum Step { Up,Down,Top,Bottom };
    int axis=0;
    bool custom=false;
    Range bounds{};
    std::function<Range(int)> query;
    std::function<void(int,float)> lines,customLines;
    Range GetRange() const;                                                   // 0xb23fb0
    void Move(Step) const;                                                    // 0xb23df0..0xb23f20
};

// Install the nine default actions before opening any menus. The scene
// stack and host stay alive while the action table can dispatch to them.
struct SceneBuiltins {
    explicit SceneBuiltins(SceneStack& scenes) : stack(scenes) {}
    SceneStack& stack;
    std::function<bool(const char*)> play;
    std::function<void(const char*)> execute;
    std::function<SceneScroll*(Element&)> scroll;
    bool PlaySound(const char*) const;
    void Install(SceneActions&);                                              // 0xb0ebf0
private:
    const SceneEntry* Owner(const Element&) const;
    void Scroll(Element&,const MauiEvent&,SceneScroll::Step);
};
} // namespace Moho::ui