#include "UISceneEdit.h"
#include "UISceneScrollBar.h"
#include "UISceneSlider.h"
#include "UISceneSlice.h"
#include <variant>

namespace Moho::ui {
struct SceneEditStorage::Data {
    std::variant<SceneEditData,SceneScrollBar,SceneSlider,SceneSlice> value;
    template<class T> explicit Data(std::in_place_type_t<T> tag) : value(tag) {}
};

SceneEditStorage::SceneEditStorage()=default;
SceneEditStorage::~SceneEditStorage()=default;                                    // 0xb14d00,0xb14d20
SceneEditStorage::SceneEditStorage(const SceneEditStorage& src) {
    if (!src.data) return;
    data=std::make_unique<Data>(*src.data);
    if (auto* edit=std::get_if<SceneEditData>(&data->value)) edit->focus.reset();
    else if (auto* bar=std::get_if<SceneScrollBar>(&data->value)) {
        bar->target=nullptr;
        bar->dragging=false;
        bar->Unbind();
    } else if (auto* slider=std::get_if<SceneSlider>(&data->value)) slider->pressed=false;
}
SceneEditStorage::SceneEditStorage(SceneEditStorage&& src) noexcept : data(std::move(src.data)) {
    // The previous control address is no longer a valid input target.
    if (!data) return;
    if (auto* edit=std::get_if<SceneEditData>(&data->value)) {
        if (edit->focus) {
            edit->focus.reset();
            edit->caret.LoseFocus();
        }
    } else if (auto* bar=std::get_if<SceneScrollBar>(&data->value)) bar->dragging=false;
    else if (auto* slider=std::get_if<SceneSlider>(&data->value)) slider->pressed=false;
}
SceneEditStorage& SceneEditStorage::operator=(SceneEditStorage src) {
    data.swap(src.data);
    return *this;
}
SceneEditData& SceneEditStorage::Edit() {                                       // 0xb14c50
    if (!GetEdit()) data=std::make_unique<Data>(std::in_place_type<SceneEditData>);
    return std::get<SceneEditData>(data->value);
}
const SceneEditData* SceneEditStorage::GetEdit() const {
    return data?std::get_if<SceneEditData>(&data->value):nullptr;
}
SceneScrollBar& SceneEditStorage::Scroll() {                                    // 0xb227d0
    if (!GetScroll()) data=std::make_unique<Data>(std::in_place_type<SceneScrollBar>);
    return std::get<SceneScrollBar>(data->value);
}
const SceneScrollBar* SceneEditStorage::GetScroll() const {
    return data?std::get_if<SceneScrollBar>(&data->value):nullptr;
}

SceneSlider& SceneEditStorage::Slider() {                                      // 0xb24100
    if (!GetSlider()) data=std::make_unique<Data>(std::in_place_type<SceneSlider>);
    return std::get<SceneSlider>(data->value);
}
const SceneSlider* SceneEditStorage::GetSlider() const {
    return data?std::get_if<SceneSlider>(&data->value):nullptr;
}

SceneSlice& SceneEditStorage::Slice() {
    if (!GetSlice()) data=std::make_unique<Data>(std::in_place_type<SceneSlice>);
    return std::get<SceneSlice>(data->value);
}
const SceneSlice* SceneEditStorage::GetSlice() const {
    return data?std::get_if<SceneSlice>(&data->value):nullptr;
}

SceneEdit EditBox(Element& e) {
    auto& edit=e.style.widget.Edit();
    return {edit.caret,e.style.text,e.rect,EditMetrics(edit.face.font.get())};
}
} // namespace Moho::ui
