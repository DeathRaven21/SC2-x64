#pragma once
#include "UIScene.h"

namespace Moho::ui {
// All scenes share one name table. The first binding for each exact name
// stays in effect until explicitly unbound.
class SceneActions {
public:
    using Handler=std::function<bool(Element&,const MauiEvent&,const std::string&)>;
    void Bind(const char* name,Handler);                                       // 0xb27110
    void Unbind(const char* name);                                             // 0xb27250
    bool Dispatch(Element&,const MauiEvent&,const char* name,const char* argument) const; // 0xb27300
    ActionSink Sink() const {
        return [this](Element& element,const MauiEvent& event,const char* name,const char* argument) {
            return Dispatch(element,event,name,argument);
        };
    }
    std::size_t Size() const { return actions.size(); }
private:
    std::map<std::string,std::shared_ptr<Handler>> actions;                    // 0x18f2450
};
} // namespace Moho::ui