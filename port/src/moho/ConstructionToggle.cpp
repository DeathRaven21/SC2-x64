#include "ConstructionController.h"
#include "ConstructionOrders.h"
#include "UserEntityIndex.h"
#include "UserOrder.h"

namespace Moho::ui {
void ConstructionController::ToggleRepeat(UserOrderContext& client) {
    ToggleQueue(client,ConstructionBar::Kind::RepeatQueue);
}

void ConstructionController::TogglePause(UserOrderContext& client) {
    ToggleQueue(client,ConstructionBar::Kind::PauseConstruction);
}

void ConstructionController::ToggleQueue(UserOrderContext& client,ConstructionBar::Kind kind) {
    auto* unit=CurrentBuilder(client);
    if (!unit) return;
    const bool repeat=kind==ConstructionBar::Kind::RepeatQueue;
    if (!unit->HasCategory(client.rules,"FACTORY") &&
        (repeat || !unit->HasCategory(client.rules,"ENGINEER"))) return;

    if (host.controller) {
        bool enabled=!(repeat?unit->mFlag220:unit->mFlag221);
        if (scene)
            if (auto* check=scene->Find(repeat?"repeat_check":"pause_check")) check->SetVisible(enabled);
        construction::SetQueueFlag(client,*unit,kind,enabled);
        return;
    }

    auto* button=scene?scene->Find(repeat?"repeat_queue":"pause_queue"):nullptr;
    if (!button) return;
    // The PC path follows the button state, which may represent a
    // mixed selection. Dispatch the radio event before submitting orders.
    const bool enabled=!button->checked;
    host.radio.Select(*button,enabled,true);
    UserEntityIndex::Visit(builders,[&](UserEntity& entity) {
        if (auto* builder=entity.ToUserUnit()) construction::SetQueueFlag(client,*builder,kind,enabled);
    });
}

void ConstructionController::PauseAll(UserOrderContext& client,const SpatialTree& world,bool pause) {
    // Only the current builder routes through the toggle. Every other
    // order is unconditional, with local flags left for the next frame.
    for (auto* builder:GatherBuilders(client,world)) {
        if (builder==CurrentBuilder(client) && builder->mFlag221!=pause) TogglePause(client);
        else client.driver.UnitCommand(builder->mId,"SetPaused",pause?"true":"false");
    }
}
} // namespace Moho::ui
