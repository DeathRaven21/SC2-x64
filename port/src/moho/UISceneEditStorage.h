#pragma once
#include <memory>

namespace Moho::ui {
struct SceneEditData;

// Most elements are not text fields. Allocate edit state only when an
// edit box is initialized, and never share a cursor across style copies.
class SceneEditStorage {
    std::unique_ptr<SceneEditData> data;
public:
    SceneEditStorage();
    ~SceneEditStorage();
    SceneEditStorage(const SceneEditStorage&);
    SceneEditStorage(SceneEditStorage&&) noexcept;
    SceneEditStorage& operator=(SceneEditStorage);
    SceneEditData& Ensure();
    const SceneEditData* Get() const { return data.get(); }
};
} // namespace Moho::ui