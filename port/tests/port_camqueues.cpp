#include "../src/moho/CameraShake.h"
#include "../src/moho/Sim.h"
#include "camqueues_fixture.h"
#include <stdexcept>
#include <vector>

namespace camqueues {
template<class Event,class Record> struct Queue {
    static_assert(sizeof(Event)==sizeof(Record));
    std::vector<Event> events;
    explicit Queue(U n) { events.reserve(n); }
    void Insert(U at,U from,const Record& value) {
        Event sample{};
        std::memcpy(&sample,&value,sizeof sample);
        const auto& source=from<events.size()?events[from]:sample;
        auto p=events.insert(events.begin()+at,source);
        Check(p==events.begin()+at);
        if constexpr (sizeof(Event)==12) {
            floats::Print(int(p-events.begin()));
            floats::Print(int(p-events.end()));
        }
    }
    void Print() const { for (auto& event:events) floats::Print(event); }
    static void LengthError() {
        std::vector<Event> items;
        try { items.reserve(items.max_size()+1); }
        catch (const std::length_error&) { return; }
        std::abort();
    }
};
struct Native {
    using Shakes=Queue<Moho::CameraShake,Shake>;
    using Follows=Queue<Moho::ProjectileCameraFollow,Follow>;
    static void Errors() { Shakes::LengthError();Follows::LengthError(); }
};
} // namespace camqueues
int main(int argc,char** argv) { return camqueues::Cases<camqueues::Native>(argc,argv); }
