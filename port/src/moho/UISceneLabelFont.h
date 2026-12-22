#pragma once
#include "UISceneScripts.h"
#include <utility>

namespace Moho::ui {
// An unsuccessful lookup retains the previous font. The requested
// key and the resolved face/size are separate parts of the control.
template<class Handle> struct SceneLabelFont {
    std::string key,family;
    int size=0;
    Handle font{};

    template<class Acquire> void Set(const std::string& face,int height,Acquire&& acquire) { // 0xb1bf60
        family=face;
        size=height;
        auto next=acquire(size,family.c_str());
        if (next) font=std::move(next);
    }

    template<class Acquire> bool Resolve(const std::string& name,const SceneFonts& fonts,Acquire&& acquire) { // 0xb1c040
        key=name;
        if (auto* value=fonts.Find(key.c_str())) {
            Set(value->family,value->size,std::forward<Acquire>(acquire));
            return true;
        }
        return false;
    }
};
} // namespace Moho::ui