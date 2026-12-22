#pragma once
#include "UIScene.h"
#include "UISceneAnimation.h"
#include "SimVectorCount.h"
#include "gpg/Bdf.h"
#include <algorithm>
#include <utility>

namespace Moho::ui {
// The x86 display stack contains two pointers per slot. A scene's own
// alias travels with it during reordering. Release its controls before
// releasing the BDF that supplied the original packed definitions.
struct SceneEntry {
    std::unique_ptr<gpg::Bdf> file;
    std::string alias;
    std::unique_ptr<Scene> scene;
    SceneAnimations animations{};
};
using SceneEntries=std::vector<SceneEntry>;

inline Scene* FindScene(const SceneEntries& entries,const char* alias) {         // 0xb26cf0
    for (const auto& entry:entries)
        if (entry.alias==alias) return entry.scene.get();
    return nullptr;
}
inline SceneEntries::iterator InsertScene(SceneEntries& entries,std::size_t index,SceneEntry entry) { // 0xb2a5f0
    if (entries.size()==entries.capacity())
        entries.reserve(SimVectorAppendCapacity<8>(entries.size()));
    return entries.insert(entries.begin()+index,std::move(entry));
}
inline void AppendScene(SceneEntries& entries,SceneEntry entry) {               // 0xb28f20
    InsertScene(entries,entries.size(),std::move(entry));
}
inline void RaiseScene(SceneEntries& entries,Scene* scene) {                    // 0xb26e50
    auto it=std::find_if(entries.begin(),entries.end(),[=](const SceneEntry& item) {
        return item.scene.get()==scene;
    });
    if (it==entries.end()) return;
    auto saved=std::move(*it);
    entries.erase(it);
    AppendScene(entries,std::move(saved));
}
inline void LowerScene(SceneEntries& entries,Scene* scene) {                    // 0xb26ee0
    auto it=std::find_if(entries.begin(),entries.end(),[=](const SceneEntry& item) {
        return item.scene.get()==scene;
    });
    if (it==entries.end()) return;
    auto saved=std::move(*it);
    entries.erase(it);
    InsertScene(entries,0,std::move(saved));
}
} // namespace Moho::ui