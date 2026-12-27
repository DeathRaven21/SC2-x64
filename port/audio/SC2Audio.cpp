#include "SC2Audio.h"
#include "AudioEvent.h"
#include "EventMixer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <limits>
#include <map>
#include <memory>

using Moho::audio::Event;
using Moho::audio::EventMixer;

struct sc2_audio {
    EventMixer mixer;
    std::map<sc2_voice,std::shared_ptr<Event>> voices;
    sc2_voice serial=0;
    bool opened=false;
    char message[320]{};

    int fail(int status,const char* reason) noexcept {
        std::snprintf(message,sizeof(message),"%s",reason);
        return status;
    }
    void collect() {
        for (auto i=voices.begin();i!=voices.end();) {
            if (i->second->State()&16) ++i;
            else i=voices.erase(i);
        }
        mixer.Update();
    }
};

namespace {
bool valid(const char* text) { return text && *text; }
bool level(float value) { return std::isfinite(value) && value>=0; }
bool valid(sc2_point p) { return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z); }
gpg::Vector3 point(sc2_point p) { return {p.x,p.y,p.z}; }

// No exception, C++ object ownership or allocator crosses the C interface.
template<class Work> int call(sc2_audio* ctx,Work work,bool opening=false) noexcept {
    if (!ctx) return SC2_AUDIO_INVALID;
    ctx->message[0]=0;
    if (!opening && !ctx->opened) return ctx->fail(SC2_AUDIO_CLOSED,"Open the sound projects first");
    try {
        const int result=work(*ctx);
        if (result==SC2_AUDIO_INVALID && !ctx->message[0]) ctx->fail(result,"Invalid argument");
        return result;
    } catch (const std::exception& e) {
        return ctx->fail(SC2_AUDIO_FAILURE,e.what());
    } catch (...) {
        return ctx->fail(SC2_AUDIO_FAILURE,"Audio operation failed");
    }
}

template<class Work> int change(sc2_audio* ctx,sc2_voice id,Work work) noexcept {
    return call(ctx,[&](sc2_audio& c)->int {
        auto it=c.voices.find(id);
        if (it==c.voices.end() || !(it->second->State()&16))
            return c.fail(SC2_AUDIO_UNKNOWN,"Voice is no longer active");
        return work(*it->second);
    });
}
} // namespace

extern "C" {
uint32_t sc2_audio_version() { return SC2_AUDIO_ABI; }
sc2_audio* sc2_audio_create() {
    try { return new sc2_audio; }
    catch (...) { return nullptr; }
}
void sc2_audio_destroy(sc2_audio* ctx) { delete ctx; }
const char* sc2_audio_error(const sc2_audio* ctx) { return ctx?ctx->message:"Missing context"; }

int sc2_audio_open(sc2_audio* ctx,const char* projects,const char* banks,int dlc) {
    return call(ctx,[&](sc2_audio& c)->int {
        if (!valid(projects) || !valid(banks) || (dlc!=0 && dlc!=1)) return SC2_AUDIO_INVALID;
        if (!c.mixer.Open(std::filesystem::u8path(projects),std::filesystem::u8path(banks),dlc!=0))
            return c.fail(SC2_AUDIO_FILES,c.mixer.Error().c_str());
        c.voices.clear();
        c.opened=true;
        return SC2_AUDIO_OK;
    },true);
}

int sc2_audio_query(sc2_audio* ctx,sc2_audio_info* out) {
    return call(ctx,[&](sc2_audio& c)->int {
        if (!out) return SC2_AUDIO_INVALID;
        c.collect();
        const auto s=c.mixer.Stats();
        *out={s.projects,s.banks,s.waves,s.events,s.references,uint32_t(c.voices.size()),
              s.starts,s.completed,s.readErrors,s.missing};
        return SC2_AUDIO_OK;
    });
}

int sc2_audio_listener(sc2_audio* ctx,sc2_point pos,sc2_point ahead,sc2_point up) {
    return call(ctx,[&](sc2_audio& c)->int {
        if (!valid(pos) || !valid(ahead) || !valid(up)) return SC2_AUDIO_INVALID;
        const auto a=point(pos),b=point(ahead),d=point(up);
        c.mixer.SetListener(0,&a,nullptr,&b,&d);
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_category(sc2_audio* ctx,const char* name,float gain,int mute) {
    return call(ctx,[&](sc2_audio& c)->int {
        if (!valid(name) || !level(gain) || (mute!=0 && mute!=1)) return SC2_AUDIO_INVALID;
        auto* bus=c.mixer.FindCategory(name);
        if (!bus) return c.fail(SC2_AUDIO_UNKNOWN,"Unknown category");
        bus->SetVolume(gain);
        bus->Mute(mute!=0);
        return SC2_AUDIO_OK;
    });
}

int sc2_audio_play(sc2_audio* ctx,const char* name,float gain,const sc2_point* pos,sc2_voice* out) {
    if (out) *out=0;
    return call(ctx,[&](sc2_audio& c)->int {
        if (!out || !valid(name) || !level(gain) || (pos && !valid(*pos))) return SC2_AUDIO_INVALID;
        Event* event=nullptr;
        if (c.mixer.GetEvent(name,0,event) || !event) return c.fail(SC2_AUDIO_UNKNOWN,"Unknown event");
        do { ++c.serial; } while (!c.serial || c.voices.count(c.serial));
        c.voices.emplace(c.serial,event->Retain());
        if (pos) event->SetPosition(point(*pos));
        event->SetVolume(gain);
        event->Start();
        c.collect();
        if (!c.voices.count(c.serial)) return c.fail(SC2_AUDIO_REJECTED,"Event was not admitted");
        *out=c.serial;
        return SC2_AUDIO_OK;
    });
}

int sc2_audio_active(sc2_audio* ctx,sc2_voice voice) {
    if (!ctx) return 0;
    auto it=ctx->voices.find(voice);
    return it!=ctx->voices.end() && (it->second->State()&16);
}
int sc2_audio_move(sc2_audio* ctx,sc2_voice voice,sc2_point pos) {
    return change(ctx,voice,[&](Event& e) {
        if (!valid(pos)) return SC2_AUDIO_INVALID;
        e.SetPosition(point(pos));
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_volume(sc2_audio* ctx,sc2_voice voice,float gain) {
    return change(ctx,voice,[&](Event& e) {
        if (!level(gain)) return SC2_AUDIO_INVALID;
        e.SetVolume(gain);
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_parameter(sc2_audio* ctx,sc2_voice voice,const char* name,float value) {
    return change(ctx,voice,[&](Event& e)->int {
        if (!valid(name) || !std::isfinite(value)) return SC2_AUDIO_INVALID;
        auto* parameter=e.GetParameter(name);
        if (!parameter) return ctx->fail(SC2_AUDIO_UNKNOWN,"Unknown event parameter");
        parameter->Set(value);
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_reset(sc2_audio* ctx,sc2_voice voice) {
    return change(ctx,voice,[](Event& e) {
        for (int i=0;i<e.ParameterCount();++i) e.GetParameter(i)->Reset();
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_stop(sc2_audio* ctx,sc2_voice voice) {
    return change(ctx,voice,[&](Event& e) {
        e.Stop(true);
        ctx->collect();
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_release(sc2_audio* ctx,sc2_voice voice) {
    return change(ctx,voice,[&](Event& e) {
        e.Stop(false);
        ctx->collect();
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_stop_all(sc2_audio* ctx) {
    return call(ctx,[](sc2_audio& c) {
        c.mixer.FindCategory("master")->StopAll();
        c.collect();
        return SC2_AUDIO_OK;
    });
}
int sc2_audio_render(sc2_audio* ctx,float* out,uint32_t frames) {
    return sc2_audio_render_interleaved(ctx,out,frames,SC2_AUDIO_CHANNELS);
}
int sc2_audio_render_interleaved(sc2_audio* ctx,float* out,uint32_t frames,uint32_t speakers) {
    return call(ctx,[&](sc2_audio& c)->int {
        if (speakers!=2 && speakers!=6 && speakers!=8) return SC2_AUDIO_INVALID;
        if (!frames) return SC2_AUDIO_OK;
        if (!out || frames>std::numeric_limits<size_t>::max()/sizeof(float)/speakers)
            return SC2_AUDIO_INVALID;
        if (!c.mixer.SetNativeSpeakers(speakers)) return SC2_AUDIO_INVALID;
        const auto before=c.mixer.Stats().readErrors;
        const auto count=c.mixer.RenderInterleaved(out,frames,speakers);
        c.collect();
        if (count!=frames || before!=c.mixer.Stats().readErrors) {
            std::fill_n(out,size_t(frames)*speakers,0.f);
            return c.fail(SC2_AUDIO_FILES,"Sound bank read failed");
        }
        return SC2_AUDIO_OK;
    });
}
} // extern "C"
