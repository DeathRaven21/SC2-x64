#include "UserWorldInput.h"
#include "DrawBox.h"
#include "DrawMath.h"
#include "EntityBlueprint.h"
#include "EntityCategory.h"
#include "GameRules.h"
#include <limits>

namespace Moho {
namespace {
gpg::AxisAlignedBox VisualBox(const WorldSelection& view,UserEntity* entity) {
    auto* unit=dynamic_cast<UserUnit*>(entity);
    draw::Box3f box;
    if (!unit || !view.bounds || !view.bounds(*unit,box)) box=draw::InvalidBox();
    return draw::Enclose(box);
}

bool SameIdleTarget(const UserSelection& cached,const UserSelection& current) {
    // 0xc14180 compares every live pair and stops at the first mismatch.
    // Even an unchanged selection with two different units resets the cycle.
    const UserEntity* target=nullptr;
    for (const auto& entry:cached) {
        if (auto* unit=entry.second.Get()) {
            if (target) return false;
            target=unit;
        }
    }
    bool found=false;
    for (const auto& entry:current) {
        if (auto* unit=entry.second.Get()) {
            if (unit!=target) return false;
            found=true;
        }
    }
    return found==(target!=nullptr);
}
} // namespace

// The x86 session listener is a global. Each native view owns its listener
// and detaches it from the selection broadcaster when the view goes away.
class SelectionCycle final : public Listener<const UserSelectionChange&> {
public:
    explicit SelectionCycle(UserOrderContext& orders) { orders.selectionChanged.Subscribe(*this); }
    void OnEvent(const UserSelectionChange& event) override {                  // 0xc10580
        if (!SameIdleTarget(mTarget,event.current)) {
            mTarget.clear();
            mStep=0;
        }
    }
    void Visit(WorldCamera& camera,const UserSelection& next,const WorldSelection& view) {
        if (mStep==0) {                                                       // 0xc105d0
            mStep=1;
            mTarget=next;
        } else if (mStep==1) {
            camera.FocusSelection(next,false,camera.Distance(),0);
            mStep=2;
        } else {
            camera.FocusBounds(VisualBox(view,next.begin()->second.Get()),0);
            camera.StopTracking();
            mStep=1;
        }
    }
private:
    UserSelection mTarget;
    int mStep=0;
};

void UserWorldInput::SelectByCategory(const char* expression,const CategorySelection& options) {
    if (!mOrders.rules) throw std::logic_error("category selection requires rules");
    auto candidates=SelectionCandidates(options.inView);
    auto category=mOrders.rules->ParseCategory(expression);
    const auto previous=CurrentSelection();
    auto next=options.add ? previous : UserSelection{};
    UserSelection builders;
    UserUnit* nearest=nullptr;
    float best=std::numeric_limits<float>::infinity();
    for (auto* entity:candidates) {
        auto* unit=dynamic_cast<UserUnit*>(entity);
        if (!unit || !CanSelect(unit) || !unit->mBlueprint) continue;
        if (options.idle && (unit->mUnitVariable.mFlags68[2] || !unit->mQueue ||
                             !unit->mQueue->Commands().empty())) continue;
        if (!category.mSet.Contains(unit->mBlueprint->mBlueprintOrdinal)) continue;
        auto isBuilder=[&] {
            return unit->HasCategory(mOrders.rules,"ENGINEER") || unit->HasCategory(mOrders.rules,"COMMAND");
        };
        if (options.excludeEngineers && isBuilder()) continue;
        if (options.nearest) {
            const auto d=unit->mPosition-mOrders.view.cursor;
            const auto distance=draw::Sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
            if (distance<best) {
                nearest=unit;
                best=float(distance);
            }
        } else if (!unit->HasState(UNITSTATE_BeingUpgraded)) {
            if (options.engineersLast && isBuilder()) builders.try_emplace(unit,unit);
            else if (options.remove && previous.count(unit)) next.erase(unit);
            else next.try_emplace(unit,unit);
        }
    }
    if (nearest) next.try_emplace(nearest,nearest);
    if (next.empty() && options.engineersLast) next=std::move(builders);

    if (options.goTo && camera && !next.empty()) {
        if (options.idle) {
            if (!mSelectionCycle) mSelectionCycle=std::make_shared<SelectionCycle>(mOrders);
            mSelectionCycle->Visit(*camera,next,selection);
        } else if (next.size()==1) {
            camera->FocusEntity(next.begin()->second.Get(),0);
        } else {
            auto combined=draw::EmptyBox();
            for (const auto& entry:next) {
                const auto box=VisualBox(selection,entry.second.Get());
                for (int i=0;i<3;++i) {
                    // JA skips only a larger minimum. Unordered minima from a missing visual survive.
                    if (!(box.low[i]>combined.low[i])) combined.low[i]=box.low[i];
                    if (combined.high[i]<box.high[i]) combined.high[i]=box.high[i];
                }
            }
            camera->FocusBounds(combined,0);
            camera->StopTracking();
        }
    }
    mOrders.Select(next,true);
}

} // namespace Moho
