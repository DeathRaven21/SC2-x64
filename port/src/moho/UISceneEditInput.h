#pragma once
#include "UIScene.h"
#include "UISceneCaret.h"

namespace Moho::ui {
struct SceneEditFocus;

class SceneEditInput {
    std::weak_ptr<SceneEditFocus> current;                                      // 0x18c98a8
    void Button(Element&,const MauiEvent&);                                     // 0xb15fd0
    void Character(Element&,const MauiEvent&,const LayerList*);                  // 0xb16150
    void Tab(Element&,const LayerList&);
    SceneEdit Box(Element&) const;
public:
    bool keyboard=true;                                                         // 0x1526a1d
    std::function<std::string()> readText;
    std::function<void(const std::wstring&)> writeText;
    std::function<EditMetrics(Element&)> metrics;

    Element* Current() const;
    void Acquire(Element&,bool keys=true);                                     // 0xb15ee0
    void Release(Element&);                                                    // 0xb15f10
    void Release() { if (auto* e=Current()) Release(*e); }
    bool Handle(Element&,const MauiEvent&,const LayerList*,const ActionSink&);  // 0xb15f80
};
} // namespace Moho::ui