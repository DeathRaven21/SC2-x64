#include "UIActionSequence.h"

namespace Moho::ui {
void Element::AddActions(int type,std::vector<Action> incoming) {
    auto pos=events.find(type);
    if (pos==events.end()) {
        CheckEventCount(events.size());
        SimVectorCount<56>(incoming.size());
        events.emplace(type,incoming);
    } else {
        auto& items=pos->second;
        for (const auto& action:incoming) InsertAction(items,items.size(),action);
    }
}
} // namespace Moho::ui