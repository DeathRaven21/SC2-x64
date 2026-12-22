#include "UISceneEdit.h"
#include "UISceneScrollBar.h"
#include "UISceneSlider.h"
#include "UISceneSlice.h"
#include "UISceneRadial.h"
#include <variant>

namespace Moho::ui {
struct SceneEditStorage::Data {
    std::variant<std::monostate,SceneEditData,SceneScrollBar,SceneSlider,SceneSlice,SceneRadial> value;
    Draw draw=nullptr;
    LabelView label=LabelView::Normal;
    std::shared_ptr<SceneEditFocus> focus; // keyboard owner for controls without a caret
};

SceneEditStorage::Data& SceneEditStorage::Ensure() {
    if (!data) data=std::make_unique<Data>();
    return *data;
}

void SceneEditStorage::SetDraw(Draw value) {
    if (value || data) Ensure().draw=value;
}

SceneEditStorage::Draw SceneEditStorage::GetDraw() const {
    return data?data->draw:nullptr;
}

void SceneEditStorage::SetLabelView(LabelView mode) {
    if (mode!=LabelView::Normal || data) Ensure().label=mode;
}

LabelView SceneEditStorage::GetLabelView() const {
    return data?data->label:LabelView::Normal;
}

std::weak_ptr<SceneEditFocus> SceneEditStorage::Focus(Element& e) {
    auto& slot=e.kind==Kind::Edit?Edit().focus:Ensure().focus;
    if (!slot) slot=std::make_shared<SceneEditFocus>(SceneEditFocus{&e});
    return slot;
}

SceneEditStorage::SceneEditStorage()=default;
SceneEditStorage::~SceneEditStorage()=default;                                    // 0xb14d00,0xb14d20
SceneEditStorage::SceneEditStorage(const SceneEditStorage& src) {
    if (!src.data) return;
    data=std::make_unique<Data>(*src.data);
    data->focus.reset();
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
    data->focus.reset();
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
    if (!GetEdit()) Ensure().value.emplace<SceneEditData>();
    return std::get<SceneEditData>(data->value);
}
const SceneEditData* SceneEditStorage::GetEdit() const {
    return data?std::get_if<SceneEditData>(&data->value):nullptr;
}
SceneScrollBar& SceneEditStorage::Scroll() {                                    // 0xb227d0
    if (!GetScroll()) Ensure().value.emplace<SceneScrollBar>();
    return std::get<SceneScrollBar>(data->value);
}
const SceneScrollBar* SceneEditStorage::GetScroll() const {
    return data?std::get_if<SceneScrollBar>(&data->value):nullptr;
}

SceneSlider& SceneEditStorage::Slider() {                                      // 0xb24100
    if (!GetSlider()) Ensure().value.emplace<SceneSlider>();
    return std::get<SceneSlider>(data->value);
}
const SceneSlider* SceneEditStorage::GetSlider() const {
    return data?std::get_if<SceneSlider>(&data->value):nullptr;
}

SceneRadial& SceneEditStorage::Radial() {                                      // 0xb1e750
    if (!GetRadial()) Ensure().value.emplace<SceneRadial>();
    return std::get<SceneRadial>(data->value);
}
const SceneRadial* SceneEditStorage::GetRadial() const {
    return data?std::get_if<SceneRadial>(&data->value):nullptr;
}

SceneSlice& SceneEditStorage::Slice() {
    if (!GetSlice()) Ensure().value.emplace<SceneSlice>();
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
