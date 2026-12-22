#pragma once
#include <memory>

namespace Moho::ui {
struct SceneEditData;
struct SceneScrollBar;
struct SceneSlider;
struct SceneSlice;

// Only some widget types need extra per-instance state. Keep the
// original storage size and let copies own separate cursor and drag state.
class SceneEditStorage {
    struct Data;
    std::unique_ptr<Data> data;
public:
    SceneEditStorage();
    ~SceneEditStorage();
    SceneEditStorage(const SceneEditStorage&);
    SceneEditStorage(SceneEditStorage&&) noexcept;
    SceneEditStorage& operator=(SceneEditStorage);
    SceneEditData& Edit();
    const SceneEditData* GetEdit() const;
    SceneScrollBar& Scroll();
    const SceneScrollBar* GetScroll() const;
    SceneSlider& Slider();
    const SceneSlider* GetSlider() const;
    SceneSlice& Slice();
    const SceneSlice* GetSlice() const;
};
using SceneWidgetStorage=SceneEditStorage;
} // namespace Moho::ui
