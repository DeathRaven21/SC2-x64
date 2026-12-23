#include "StrategicMarkers.h"
#include "StrategicSettings.h"
#include "UISceneDefaults.h"
#include "UISceneStack.h"
#include "UISceneTextures.h"
#include "UISceneTicks.h"

namespace Moho {
namespace {
void Geometry(ui::Element& target,const ui::Element& source) {
    target.rect=source.rect;
    target.mUnknown18=source.mUnknown18;
    target.mUnknown1C=source.mUnknown1C;
    target.rotation=source.rotation;
}
} // namespace

StrategicMarkers::StrategicMarkers(ui::Scene& scene,ui::SceneStackHost& host)
    : mScene(scene),mCurrent(&host.current),mHost(&host) {}

StrategicMarker* StrategicMarkers::Find(unsigned id) {
    auto it=mMarkers.find(id);
    return it==mMarkers.end()?nullptr:&it->second;
}

StrategicMarker* StrategicMarkers::Create(unsigned id,const std::string& rollover,
                                           const ui::SceneCheckbox& checkbox) {
    auto* shape=mScene.Find("cb_lrg");
    auto* count=mScene.Find("count_lrg");
    if (!shape || !count) return nullptr;
    auto [at,inserted]=mMarkers.try_emplace(id);
    auto& marker=at->second;
    if (!inserted) return &marker;
    try {
        auto& box=marker.box;
        box.kind=ui::Kind::Checkbox;
        box.name="clump_"+std::to_string(int(id));
        // The final setter argument repeats the disabled checked image.
        box.style.textures=shape->style.textures;
        box.style.textures[7]=box.style.textures[6];
        Geometry(box,*shape);
        box.secondary=true;
        box.order=int(id+1000);
        box.userData=int(id);
        box.SetVisible(StrategicSettings::alwaysVisible);
        box.style.opacity=StrategicSettings::unselectedAlpha;
        marker.textures=checkbox.textures;
        checkbox.Refresh(box);
        marker.height=box.rect.y1-box.rect.y0;
        marker.width=box.rect.x1-box.rect.x0;
        box.AddActions(22,{{"SelectClump",{}}});
        box.AddActions(2,{{"PlaySound",rollover}});

        auto& label=marker.label;
        label=ui::NewLabel("label_"+std::to_string(int(id)));
        label.style.horizontal=1;
        label.style.vertical=1;
        label.style.font=count->style.font;
        Geometry(label,*count);
        label.skipHit=true;
        label.order=box.order;
        label.style.color=count->style.color;
        label.SetVisible(StrategicSettings::alwaysVisible);
        label.SetParent(&box);
        mScene.AddLayer(box);
        mScene.AddLayer(label);
    } catch (...) {
        Remove(id);
        throw;
    }
    return &marker;
}

void StrategicMarkers::Remove(unsigned id) {
    auto it=mMarkers.find(id);
    if (it==mMarkers.end()) return;
    auto& marker=it->second;
    for (auto* item:{&marker.box,&marker.label}) {
        if (mCurrent && *mCurrent==item) *mCurrent=nullptr;
        if (mHost && mHost->capture==item) mHost->capture=nullptr;
        if (mHost && mHost->ticks && mHost->ticks->focus==item) mHost->ticks->focus=nullptr;
        if (marker.textures) marker.textures->Forget(*item);
    }
    marker.box.SetParent(nullptr);
    marker.label.SetParent(nullptr);
    mScene.DetachLayer(&marker.box);
    mScene.DetachLayer(&marker.label);
    mMarkers.erase(it);
}

void StrategicMarkers::Clear() {
    while (!mMarkers.empty()) Remove(mMarkers.begin()->first);
}
} // namespace Moho
