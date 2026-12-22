#pragma once
#include "UIScene.h"
#include "UISceneCaret.h"
#include "UISceneLabelFont.h"
#include "D3DFont.h"

namespace Moho::ui {
struct SceneEditFocus { Element* item; };

struct SceneEditData {
    SceneCaret caret;
    float period=1,low=0,high=1;
    unsigned selectedColor=0xffffffff,highlight=0,caretColor=0xffffffff;
    SceneLabelFont<CD3DFont::Ptr> face;
    std::shared_ptr<SceneEditFocus> focus;

    void Tick(float dt) { caret.Tick(dt,period,low,high); }
    template<class Acquire> void Prepare(Element& e,const SceneFonts& fonts,Acquire&& acquire) {
        face.Resolve(e.style.font,fonts,std::forward<Acquire>(acquire));           // 0xb15d70,0xb15e50
        if (face.font) {
            SceneEdit edit{caret,e.style.text,e.rect,EditMetrics(face.font.get())};
            edit.FitRight(edit.Length()-caret.cursor);
        }
    }
};

SceneEdit EditBox(Element&);
} // namespace Moho::ui