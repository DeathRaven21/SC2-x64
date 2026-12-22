#include "UISceneDisplay.h"
#include <stdexcept>

namespace Moho::ui {
SceneDisplay& SceneDisplay::Get() {
    static SceneDisplay display;
    return display;
}

void SceneDisplay::CheckPending(std::size_t n) {                                // 0xb2cef0
    if (n>=0x3fffffffu) throw std::length_error("list<T> too long");
}
void SceneDisplay::CheckActive(std::size_t n) {                                 // 0xb2af60
    if (n>=0x3ffffffeu) throw std::length_error("map/set<T> too long");
}
template<class... Args> void SceneDisplay::Callbacks<Args...>::Add(Callback fn) {
    removals.remove(fn);
    if (!active.count(fn)) {
        CheckPending(additions.size());
        additions.push_back(fn);
    }
}
template<class... Args> void SceneDisplay::Callbacks<Args...>::Remove(Callback fn) {
    additions.remove(fn);
    if (active.count(fn)) {
        CheckPending(removals.size());
        removals.push_back(fn);
    }
}
template<class... Args> void SceneDisplay::Callbacks<Args...>::InsertPending() {
    while (!additions.empty()) {
        auto fn=additions.front();
        additions.pop_front();
        if (!active.count(fn)) {
            CheckActive(active.size());
            active.insert(fn);
        }
    }
}
template<class... Args> void SceneDisplay::Callbacks<Args...>::ErasePending() {
    while (!removals.empty()) {
        auto fn=removals.front();
        removals.pop_front();
        active.erase(fn);
    }
}
template<class... Args> void SceneDisplay::Callbacks<Args...>::Notify(bool addFirst,Args... args) {
    if (addFirst) InsertPending();
    ErasePending();
    if (!addFirst) InsertPending();
    for (auto fn:active) fn(args...);
}
template struct SceneDisplay::Callbacks<>;
template struct SceneDisplay::Callbacks<float>;
} // namespace Moho::ui
