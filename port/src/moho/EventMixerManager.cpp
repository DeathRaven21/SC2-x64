#include "EventMixerImpl.h"
#include "SoundManager.h"

namespace Moho::audio {

bool EventMixer::Connect() {
    if (!data) { error="Open audio projects first";return false; }
    auto& sound=SoundManager::Get();
    if (data->connection && sound.system==this) return true;
    if (!sound.AttachMixer(*this)) { error="A sound mixer is already attached";return false; }
    static const Data::Connection binding{sound.gain,sound.voice,sound.compressor,[](EventMixer& mixer) {
        auto& manager=SoundManager::Get();
        if (manager.system==&mixer) manager.Shutdown();
    }};
    data->connection=&binding;
    error.clear();
    return true;
}
} // namespace Moho::audio
