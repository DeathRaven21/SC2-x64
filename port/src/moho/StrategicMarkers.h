#pragma once
#include "StrategicMarker.h"
#include <map>

namespace Moho {
namespace ui { struct SceneStackHost; }
// Controls are borrowed by the foreground scene until removal. Both the
// scene and the optional hover slot must outlive this owner.
class StrategicMarkers {
public:
    explicit StrategicMarkers(ui::Scene& scene,ui::Element** current=nullptr)
        : mScene(scene),mCurrent(current) {}
    StrategicMarkers(ui::Scene&,ui::SceneStackHost&);
    ~StrategicMarkers() { Clear(); }
    StrategicMarkers(const StrategicMarkers&)=delete;
    StrategicMarkers& operator=(const StrategicMarkers&)=delete;

    StrategicMarker* Create(unsigned id,const std::string& rollover,
                            const ui::SceneCheckbox&);                         // 0xc14f00
    StrategicMarker* Find(unsigned id);
    void Remove(unsigned id);                                                  // 0xc15560
    void Clear();
private:
    ui::Scene& mScene;
    ui::Element** mCurrent;
    ui::SceneStackHost* mHost=nullptr;
    struct Item : StrategicMarker { ui::SceneTextures* textures=nullptr; };
    std::map<unsigned,Item> mMarkers;
};
} // namespace Moho
