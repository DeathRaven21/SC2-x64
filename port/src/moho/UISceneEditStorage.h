#pragma once
#include <memory>

namespace Moho { class PrimBatcher; }
namespace Moho::ui {
struct Element;
struct SceneEditFocus;
struct SceneEditData;
struct SceneScrollBar;
struct SceneSlider;
struct SceneSlice;
struct SceneRadial;
enum class LabelView { Normal,Bottom,TrimOldest };

// Only some widget types need extra per-instance state. Keep the
// original storage size and let copies own separate cursor and drag state.
class SceneEditStorage {
    struct Data;
    std::unique_ptr<Data> data;
    Data& Ensure();
public:
    SceneEditStorage();
    ~SceneEditStorage();
    SceneEditStorage(const SceneEditStorage&);
    SceneEditStorage(SceneEditStorage&&) noexcept;
    SceneEditStorage& operator=(SceneEditStorage);
    using Draw=void(*)(const Element&,PrimBatcher&);
    void SetDraw(Draw);                                                       // +0x74
    Draw GetDraw() const;
    void SetLabelView(LabelView);
    LabelView GetLabelView() const;
    std::weak_ptr<SceneEditFocus> Focus(Element&);
    SceneEditData& Edit();
    const SceneEditData* GetEdit() const;
    SceneScrollBar& Scroll();
    const SceneScrollBar* GetScroll() const;
    SceneSlider& Slider();
    const SceneSlider* GetSlider() const;
    SceneRadial& Radial();
    const SceneRadial* GetRadial() const;
    SceneSlice& Slice();
    const SceneSlice* GetSlice() const;
};
using SceneWidgetStorage=SceneEditStorage;
} // namespace Moho::ui
