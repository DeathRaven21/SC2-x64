#include "UISceneEdit.h"

namespace Moho::ui {
SceneEditStorage::SceneEditStorage()=default;
SceneEditStorage::~SceneEditStorage()=default;                                    // 0xb14d00,0xb14d20
SceneEditStorage::SceneEditStorage(const SceneEditStorage& src) {
    if (!src.data) return;
    data=std::make_unique<SceneEditData>(*src.data);
    data->focus.reset();
}
SceneEditStorage::SceneEditStorage(SceneEditStorage&& src) noexcept : data(std::move(src.data)) {
    // The previous control address is no longer a valid input target.
    if (data && data->focus) {
        data->focus.reset();
        data->caret.LoseFocus();
    }
}
SceneEditStorage& SceneEditStorage::operator=(SceneEditStorage src) {
    data.swap(src.data);
    return *this;
}
SceneEditData& SceneEditStorage::Ensure() {                                      // 0xb14c50
    if (!data) data=std::make_unique<SceneEditData>();
    return *data;
}

SceneEdit EditBox(Element& e) {
    auto& edit=e.style.edit.Ensure();
    return {edit.caret,e.style.text,e.rect,EditMetrics(edit.face.font.get())};
}
} // namespace Moho::ui