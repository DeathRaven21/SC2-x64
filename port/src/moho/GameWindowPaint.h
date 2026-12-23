#pragma once
#include <cstdint>
#include <memory>
#include <typeinfo>

namespace Moho {
// The host owns the event type identifier and the two borrowed pointers.
// As in wxEvent's copy constructor, the wxObject reference data belongs
// to the original event alone. The copy starts with no reference data.
struct GamePaintEvent final {
    std::shared_ptr<void> referenceData;
    void* object=nullptr;
    int type=0;
    std::int32_t timestamp=0;
    int id=0;
    void* callbackData=nullptr;
    bool flag1C=false,flag1D=false;

    explicit GamePaintEvent(int windowId,int eventType=0)                       // 0xca4ed0
        : type(eventType),id(windowId) {}
    GamePaintEvent(const GamePaintEvent& e)                                    // 0xca4e10
        : object(e.object),type(e.type),timestamp(e.timestamp),id(e.id),
          callbackData(e.callbackData),flag1C(e.flag1C),flag1D(e.flag1D) {}
    GamePaintEvent& operator=(const GamePaintEvent&)=delete;
    ~GamePaintEvent()=default;                                                  // 0xca4d70, 0xca4dc0
    const std::type_info& ClassInfo() const { return typeid(GamePaintEvent); }  // 0xca4db0
    std::unique_ptr<GamePaintEvent> Clone() const {                             // 0xca4e70
        return std::make_unique<GamePaintEvent>(*this);
    }
};
} // namespace Moho
