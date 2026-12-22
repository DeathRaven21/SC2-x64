#include "RangeLayers.h"
#include "CameraImpl.h"
#include "D3DDevice.h"
#include "RangeGraphics.h"
#include "RangeRegistry.h"
#include "SceneRender.h"
#include "ShaderPrograms.h"
#include "StrategicSettings.h"
#include "UnitBlueprint.h"
#include "gpg/PipelineState.h"

namespace Moho {
namespace {
using Settings=draw::SceneRenderSettings;

bool Aggregate(const RangeFilter& filter) {
    return filter.name=="AllMilitary" || filter.name=="AllIntel";
}
bool Matches(const RangeFilter& filter,const RUnitBlueprint* bp) {
    return bp && filter.categories.mSet.Contains(unsigned(bp->mBlueprintOrdinal));
}
UserArmy* Focus(const RangeView& view) {
    return view.frames.Player().Army(view.orders.view.army);
}
UserArmy* Owner(const RangeView& view,const UserEntity& entity) {
    unsigned index=(entity.mId.value>>20)&255;
    return index==255?nullptr:view.frames.Player().Army(index);
}
bool Extract(RangeRing& ring,const RangeView& view,const RangeFilter& filter,
             const RangeExtractor& extractor,const UserUnit& unit) {
    if (!Matches(filter,dynamic_cast<const RUnitBlueprint*>(unit.mBlueprint))) return false;
    const auto& entries=view.frames.Entries();
    auto found=entries.find(unit.mId.value);
    if (found==entries.end() || found->second.object.get()!=&unit) return false;
    return extractor.Extract(ring,{unit,found->second,view.orders,view.fraction,view.keys});
}

void All(const RangeView& view,const RangeFilter& filter,                       // 0x9f2060
         const SpatialTree::Results& objects,RangeRings& rings) {
    rings.Clear();
    auto* extractor=RangeRegistry::Get().Find(filter.name);
    if (!extractor) return;
    auto* focus=Focus(view);
    for (auto* entry:objects) {
        auto* entity=static_cast<UserEntity*>(entry);
        if (!entity || entity->mBeingBuilt || Owner(view,*entity)!=focus) continue;
        auto* unit=dynamic_cast<UserUnit*>(entity);
        RangeRing ring;
        if (unit && !unit->mDead && Extract(ring,view,filter,*extractor,*unit))
            rings.Add(ring);
    }
}

void Selected(const RangeView& view,const RangeFilter& filter,RangeRings& rings) { // 0x9f2290
    rings.Clear();
    if (!Settings::renderSelectedRanges || Aggregate(filter)) return;
    auto* focus=Focus(view);
    if (!focus) return;
    auto* extractor=RangeRegistry::Get().Find(filter.name);
    if (!extractor) return;
    for (const auto& selected:view.orders.Selected()) {
        auto* unit=dynamic_cast<UserUnit*>(selected.second.Get());
        RangeRing ring;
        if (unit && Owner(view,*unit)==focus && Extract(ring,view,filter,*extractor,*unit))
            rings.Add(ring);
    }
}

struct RangeDevice final : RangeLayers {
    CD3DDevice& device;
    ShaderConstants& constants;
    RangeGraphics<gpg::gal::Renderer,CD3DDevice,RangeDevice> graphics;

    RangeDevice(RangeRenderer& range,CD3DDevice& d,ShaderPrograms& library)
        : device(d),constants(library.Constants()),graphics{range,*d.GetRenderer(),d,library,*this} {}
    void GlobalColor(const gpg::Vector4& v) {
        constants.SetVector(ShaderConstants::Device(),constants[ShaderSemantic::GlobalColor],v);
    }
    void Draw(const gpg::Vector4& color,const RangeRings& rings,bool cutout) override {
        graphics.Draw(color,rings,cutout);
    }
    void Offset(float x,float y) override {
        constants.SetVector2(ShaderConstants::Device(),constants[ShaderSemantic::ScreenTexOffset],x,y);
    }
    unsigned Width(unsigned head) override { return device.Width(head); }
    unsigned Height(unsigned head) override { return device.Height(head); }
};
} // namespace

void RangeLayers::Build(const RangeRenderer& range,const RangeView& view,RangeRings& rings) {
    auto event=UserWorldView(view.orders).PrimaryEvent(view.cursor,0);
    if (event.kind!=WorldOrderEvent::Place && event.kind!=WorldOrderEvent::Build) return;
    auto* bp=dynamic_cast<const RUnitBlueprint*>(event.blueprint);
    if (!bp) return;
    for (const auto& entry:range.filters) {
        const auto& filter=entry.second;
        auto* extractor=RangeRegistry::Get().Find(filter.name);
        if (!extractor || Aggregate(filter) || filter.name=="WaypointAbility" || !Matches(filter,bp))
            continue;
        RangeRing ring;
        if (!extractor->Extract(ring,*bp,view.cursor.position)) continue;
        rings.Clear();
        rings.Add(ring);
        Draw(filter.normal,rings,true);
    }
}

void RangeLayers::Rollover(const RangeRenderer& range,const RangeView& view,RangeRings& rings) {
    if (!Settings::renderHighlightedRanges) return;
    auto* unit=dynamic_cast<UserUnit*>(view.cursor.target.Get());
    auto* focus=Focus(view);
    if (!unit || !focus || Owner(view,*unit)!=focus) return;
    for (const auto& filter:range.active) {
        auto* extractor=RangeRegistry::Get().Find(filter.name);
        if (!extractor || Aggregate(filter) || filter.name=="WaypointAbility") continue;
        RangeRing ring;
        if (!Extract(ring,view,filter,*extractor,*unit)) continue;
        rings.Clear();
        rings.Add(ring);
        Draw(filter.rollover,rings,true);
    }
}

void RangeLayers::Area(const RangeView& view,RangeRings& rings) {
    rings.Clear();
    const auto& p=view.cursor.position;
    rings.Add({p.x,p.z,0,view.areaRadius-Settings::intelFeather});
    Draw(view.areaColor,rings,false);
}

void RangeLayers::Render(RangeRenderer& range,const RangeView& view,unsigned head,float distance,
                         const Target& first,const Target& second) {
    range.targets={first,second};
    range.pass=0;
    const auto& target=first->GetContext();
    Offset(.5f/float(int(target.width)),.5f/float(int(target.height)));

    RangeRings rings;
    rings.NoRush(Focus(view));
    Draw({.9f,.5f,.05f,.2f},rings,false);
    if (Settings::renderBuildRanges) Build(range,view,rings);
    if (!range.active.empty() && distance>=StrategicSettings::zoomLowerBound) {
        gpg::fastvector_n<void*,100> objects;
        view.frames.Scene().Query(0x100,objects);
        for (const auto& filter:range.active) {
            if (filter.name=="Maximum" || filter.name=="WaypointAbility") continue;
            All(view,filter,objects,rings);
            Draw(filter.normal,rings,filter.cutout);
        }
    }
    for (const auto& filter:range.active) {
        Selected(view,filter,rings);
        Draw(filter.selected,rings,filter.cutout);
    }
    Rollover(range,view,rings);
    if (view.areaSelection) Area(view,rings);

    range.targets[0].reset();
    range.targets[1].reset();
    float x=float(.5/double(Width(head)));
    float y=float(.5/double(Height(head)));
    Offset(x,y);
}

void DrawRanges(RangeRenderer& range,CD3DDevice& device,ShaderPrograms& shaders,
                const RangeView& view,unsigned head,const CameraImpl& camera,
                const RangeLayers::Target& first,const RangeLayers::Target& second) {
    RangeDevice(range,device,shaders).Render(range,view,head,camera.Distance(),first,second);
}
} // namespace Moho
