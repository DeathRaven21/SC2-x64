#pragma once
#include <functional>
#include <memory>

namespace Moho {
// Shared periodic output callback. A test or a device with an existing
// scheduler can provide the wakeups directly.
struct MovieAudioPump {
    virtual ~MovieAudioPump()=default;
    virtual bool Start(int priority,unsigned delayMs,std::function<void()> tick)=0;
    virtual void Stop()=0;
    static std::unique_ptr<MovieAudioPump> Create();
};
} // namespace Moho
