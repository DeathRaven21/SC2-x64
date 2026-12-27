#pragma once
#include "pc_audio_runtime.h"
#include <cmath>

namespace pcaudio {
static U bits(float v) {
    U word;
    std::memcpy(&word,&v,sizeof(v));
    return word;
}
template<size_t N>
bool valid(const char (&path)[N]) {
    return path[0] && std::memchr(path,0,N);
}
static bool valid(Frame::Vector v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

struct Bus {
    U handle=0;
    Frame::Bus previous{};
    bool apply(U events,const Frame::Bus& bus) {
        if (!valid(bus.path) || !std::isfinite(bus.volume)) return false;
        bool first=!handle || std::strcmp(previous.path,bus.path);
        if (first) {
            handle=0;
            if (Call(Slot(events,14),{},{events,P(bus.path),P(&handle)}) || !handle) return false;
        }
        if ((first || previous.volume!=bus.volume) &&
            Call(Slot(handle,7),{},{handle,bits(bus.volume)})) return false;
        if ((first || previous.muted!=bus.muted) &&
            Call(Slot(handle,13),{},{handle,bus.muted})) return false;
        previous=bus;
        return true;
    }
};

struct Voice {
    U id=0,handle=0,changes[Frame::controls]{};
    bool wanted=false,releasing=false;
    float volume=-1;
    void stop() {
        if (handle) Call(0xdf47c0,{},{handle,1});
        *this={};
    }
    bool release() {
        if (releasing) return true;
        if (!handle || Call(0xdf47c0,{},{handle,0})) return false;
        releasing=true;
        return true;
    }
    bool playing() const {
        U state=0;
        return handle && !Call(0xdf4d20,{},{handle,P(&state)}) && (state&16);
    }
    bool update(const Frame::Voice& v) {
        if (v.located && (!valid(v.position) || Call(0xdf4b90,{},{handle,P(&v.position),0,0})))
            return false;
        if (v.volume!=volume) {
            if (Call(0xdf4a00,{},{handle,bits(v.volume)})) return false;
            volume=v.volume;
        }
        for (U i=0;i<v.count;++i) {
            auto& c=v.params[i];
            if (!c.change || changes[i]==c.change) continue;
            U parameter=0;
            if (Call(0xdf4820,{},{handle,i,P(&parameter)}) || !parameter) return false;
            if (c.reset) {
                if (Call(0xdf88c0,{},{parameter})) return false;
            } else if (!std::isfinite(c.value) || Call(0xdf8740,{},{parameter,bits(c.value)})) return false;
            changes[i]=c.change;
        }
        return true;
    }
};

struct Events {
    Runtime runtime;
    Bus buses[Frame::buses]{};
    Voice voices[Frame::voices]{};
    Moho::audio::Reverb reverb=Moho::audio::ReverbOff;
    float compressor[4]{};
    bool first=true;

    bool settings(const Frame::Request& req) {
        if (std::memcmp(&reverb,&req.reverb,sizeof(reverb))) {
            if (Call(Slot(runtime.events,24),{},{runtime.events,P(&req.reverb)})) return false;
            reverb=req.reverb;
        }
        for (U i=0;i<4;++i) {
            if (!first && req.compressor[i]==compressor[i]) continue;
            if (!std::isfinite(req.compressor[i]) ||
                Call(0xe2bc84,{},{runtime.compressor,i,bits(req.compressor[i])})) return false;
            compressor[i]=req.compressor[i];
        }
        first=false;
        return true;
    }

    Voice* find(U id) {
        for (auto& v:voices) if (v.id==id) return &v;
        return nullptr;
    }
    Frame::Status start(const Frame::Voice& v) {
        U event=0;
        auto system=runtime.events;
        auto result=Call(Slot(system,19),{},{system,P(v.path),0,P(&event)});
        if (result || !event) return Frame::Rejected;
        // The project can steal a previous instance when a group is full.
        for (auto& old:voices) if (old.handle==event) old={};
        auto* voice=find(0);
        if (!voice) return Frame::Failed;
        voice->id=v.id;
        voice->handle=event;
        if (!voice->update(v)) {
            voice->stop();
            return Frame::Failed;
        }
        if (Call(0xdf4790,{},{event})) {
            voice->stop();
            return Frame::Rejected;
        }
        return Frame::Playing;
    }

    U mix(Frame& frame) {
        const auto& req=frame.input;
        auto& reply=frame.output;
        if (req.busCount>Frame::buses || req.voiceCount>Frame::voices ||
            !valid(req.listener) || !valid(req.forward) || !valid(req.up)) return 30;
        if (!settings(req)) return 34;
        for (U i=0;i<req.busCount;++i)
            if (!buses[i].apply(runtime.events,req.bus[i])) return 100+i;
        const Frame::Vector zero{};
        if (Call(Slot(runtime.events,34),{},{runtime.events,0,P(&req.listener),P(&zero),
                                             P(&req.forward),P(&req.up)})) return 31;

        // Match IDs before allocating new instances. An omitted ID has been
        // stopped even when the client restarted the same event by name.
        bool fresh[Frame::voices]{};
        for (auto& voice:voices) voice.wanted=false;
        for (U i=0;i<req.voiceCount;++i) {
            const auto& v=req.voice[i];
            if (!v.id || v.release>1 || !valid(v.path) || !std::isfinite(v.volume) || v.count>Frame::controls)
                return 32;
            auto* voice=find(v.id);
            fresh[i]=!voice;
            if (voice) voice->wanted=true;
        }
        for (auto& voice:voices) if (voice.id && !voice.wanted) voice.stop();
        for (U i=0;i<req.voiceCount;++i) {
            auto* voice=find(req.voice[i].id);
            reply.state[i]=Frame::Playing;
            if (voice && !voice->update(req.voice[i])) {
                reply.state[i]=voice->playing()?Frame::Failed:Frame::Finished;
                voice->stop();
            }
        }
        for (U i=0;i<req.voiceCount;++i) {
            const auto& v=req.voice[i];
            if (fresh[i]) reply.state[i]=start(v);
            if (v.release && reply.state[i]==Frame::Playing) {
                auto* voice=find(v.id);
                if (voice && !voice->release()) {
                    reply.state[i]=voice->playing()?Frame::Failed:Frame::Finished;
                    voice->stop();
                }
            }
        }
        if (!runtime.render(reply)) return 33;
        for (U i=0;i<req.voiceCount;++i) {
            if (reply.state[i]!=Frame::Playing) continue;
            auto* voice=find(req.voice[i].id);
            if (!voice || !voice->playing()) {
                if (voice) *voice={};
                reply.state[i]=Frame::Finished;
            }
        }
        return 0;
    }
};
} // namespace pcaudio
