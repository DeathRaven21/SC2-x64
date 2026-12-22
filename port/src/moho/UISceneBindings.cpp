#include "UISceneBindings.h"
#include "UIMap.h"

namespace Moho::ui {
void SceneActions::Bind(const char* name,Handler handler) {
    if (actions.find(name)!=actions.end()) return;
    CheckMapSize<32>(actions.size());
    actions.emplace(name,std::make_shared<Handler>(std::move(handler)));
}

void SceneActions::Unbind(const char* name) {
    auto it=actions.find(name);
    if (it!=actions.end()) actions.erase(it);
}

bool SceneActions::Dispatch(Element& element,const MauiEvent& event,
                            const char* name,const char* argument) const {
    auto it=actions.find(name);
    if (it==actions.end()) return false;
    // A handler may remove its menu, including its own binding.
    auto handler=it->second;
    return (*handler)(element,event,std::string(argument));
}
} // namespace Moho::ui