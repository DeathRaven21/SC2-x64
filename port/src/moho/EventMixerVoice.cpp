#include "EventMixerImpl.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace Moho::audio {
namespace {
float Fraction(float value) {
    return std::isfinite(value)?std::clamp(value,0.f,1.f):0.f;
}

// The project stores horizontal positions in normalized parameter space,
// including for descending ranges. Linear interpolation preserves the
// authored values at each knot. Curve tangents are not supplied here.
float Sample(const CurveInfo& curve,float x) {
    const auto& knots=curve.points;
    if (knots.empty()) return 1;
    if (x<=knots.front().x) return knots.front().y;
    for (size_t i=1;i<knots.size();++i) {
        const auto& a=knots[i-1];
        const auto& b=knots[i];
        if (x>b.x || b.x<=a.x) continue;
        const float t=Fraction((x-a.x)/(b.x-a.x));
        return a.y+(b.y-a.y)*t;
    }
    return knots.back().y;
}
} // namespace

EventMixer::Data::Control::Control(const ParameterInfo& p):info(p),normalized(Fraction(p.initial)) {}
void EventMixer::Data::Control::Set(float value) {
    if (!std::isfinite(value)) return;
    normalized=info.minimum==info.maximum?0:Fraction((value-info.minimum)/(info.maximum-info.minimum));
    this->value=value;
    reset=false;
    if (!++revision) ++revision;
    released=false;
}
void EventMixer::Data::Control::Reset() {
    reset=true;
    if (!++revision) ++revision;
    if (info.mode==3 && info.velocity!=0) released=true;
    else normalized=Fraction(info.initial);
}
void EventMixer::Data::Control::Advance(float seconds) {
    if (info.mode==2 || released) normalized=Fraction(normalized+seconds*info.velocity);
}

EventMixer::Data::Instance::Instance(Data& d,const AudioProject& p,const EventInfo& e,Bus& b)
    :owner(d),project(p),info(e),bus(b) {
    controls.reserve(e.parameters.size());
    for (const auto& param:e.parameters) controls.emplace_back(param);
}

std::shared_ptr<Event> EventMixer::Data::Instance::Retain() {
    // The Lua VM can collect a handle after the player has closed the device.
    // Keep the referenced event and its immutable catalog alive together.
    struct Lease {
        std::shared_ptr<Data> data;
        std::shared_ptr<Instance> event;
    };
    auto lease=std::make_shared<Lease>(Lease{owner.shared_from_this(),shared_from_this()});
    return std::shared_ptr<Event>(lease,this);
}
bool EventMixer::Data::Instance::IntProperty(const char* key,int& value) {
    return key && info.IntProperty(key,value);
}
bool EventMixer::Data::Instance::FloatProperty(const char* key,float& value) {
    return key && info.FloatProperty(key,value);
}
Parameter* EventMixer::Data::Instance::GetParameter(const char* name) {
    if (!name) return nullptr;
    auto* p=info.FindParameter(name);
    return p?&controls[size_t(p-info.parameters.data())]:nullptr;
}
Parameter* EventMixer::Data::Instance::GetParameter(int index) {
    return index>=0 && index<int(controls.size())?&controls[size_t(index)]:nullptr;
}
void EventMixer::Data::Instance::SetCallback(Callback fn,unsigned code) {
    next=fn;
    nextId=code;
}
void EventMixer::Data::Instance::SetVolume(float value) {
    if (std::isfinite(value)) volume=std::max(0.f,value);
}
void EventMixer::Data::Instance::Start() {
    if (playing) Stop(true);
    const bool admitted=owner.Admit(*this);
    complete=std::exchange(next,nullptr);
    id=std::exchange(nextId,0u);
    playing=true;
    ++owner.stats.starts;
    if (admitted && owner.playback && !owner.failed) {
        // A restarted handle can replace the same name in a single frame.
        if (!++owner.nextPlaybackId) ++owner.nextPlaybackId;
        playbackId=owner.nextPlaybackId;
        return;
    }
    if (admitted && !owner.playback) for (const auto& layer:info.layers)
        for (const auto& region:layer.regions) tracks.emplace_back(layer,region);
    if (tracks.empty()) Stop(true);
}
void EventMixer::Data::Instance::Stop(bool) {
    if (!playing) return;
    playing=false;
    tracks.clear();
    ++owner.stats.completed;
    auto fn=std::exchange(complete,nullptr);
    auto code=std::exchange(id,0u);
    if (fn) fn(this,4,code);
}
void EventMixer::Data::Instance::Enter(Track& track) {
    auto& def=project.Definitions()[track.region.definition];
    if (def.variants.empty()) return;
    auto& wave=owner.Choose(def);
    auto& bank=owner.banks.at(wave.bank);
    auto& sample=bank.Samples()[wave.index];
    auto& profile=project.Profiles()[def.profile];
    // Mode 0 supplies the sustained layers in the PC title, environment
    // and unit movement sounds. Mode 1 supplies the one-shot UI and VO.
    track.gain=track.region.volume*profile.volume*(sample.volume/255.f);
    if (!track.voice.Start(bank,wave.index,track.region.mode==0) ||
        !track.voice.Rate(std::exp2(double(info.pitch)))) {
        track.voice.Stop();
        ++owner.stats.readErrors;
    }
}
void EventMixer::Data::Instance::Spatial(float& left,float& right) {
    // An event without explicit 3D attributes still starts at world zero.
    // The PC runtime evaluates its distance curve from the current listener.
    if (!info.Is3D()) return;
    const auto& a=owner.listener;
    const float x=position.x-a.x,y=position.y-a.y,z=position.z-a.z;
    const float distance=std::sqrt(x*x+y*y+z*z);
    if (auto* d=GetParameter("(distance)")) d->Set(distance);
    else if (distance>info.minDistance && distance>0) {
        const float factor=distance>=info.maxDistance?0:info.minDistance/distance;
        left*=factor;
        right*=factor;
    }
    if (!(distance>0)) return;
    const auto& f=owner.forward;
    const auto& u=owner.up;
    // The game's listener is right-handed. With a downward view and
    // north (-Z) pointing up on screen, +X belongs on the right.
    const float rx=f.y*u.z-f.z*u.y,ry=f.z*u.x-f.x*u.z,rz=f.x*u.y-f.y*u.x;
    const float len=std::sqrt(rx*rx+ry*ry+rz*rz);
    if (!(len>0)) return;
    const float pan=std::clamp((rx*x+ry*y+rz*z)/(distance*len),-1.f,1.f);
    if (pan<0) right*=std::sqrt(1+pan);
    else left*=std::sqrt(1-pan);
}
float EventMixer::Data::Instance::Level(const LayerInfo& layer) const {
    float gain=1;
    for (auto& curve:layer.curves) {
        if (curve.kind==12) gain*=Sample(curve,controls[curve.parameter].normalized);
    }
    return gain;
}
void EventMixer::Data::Instance::Mix(float* stereo,unsigned frames,unsigned& channels) {
    float left=volume*info.volume*bus.Gain(),right=left;
    Spatial(left,right);
    bool live=false;
    for (auto& t:tracks) {
        const int index=t.layer.parameter;
        const float x=index<0?0.f:controls[size_t(index)].normalized;
        const auto& r=t.region;
        const bool inside=index<0 || (x>=r.start && x<=r.start+r.length);
        if (inside && !t.inside) Enter(t);
        if (!inside) t.voice.Stop();
        t.inside=inside;
        if (!t.voice.Playing()) continue;
        if (channels) {
            --channels;
            const float scale=t.gain*Level(t.layer);
            t.voice.Mix(stereo,frames,left*scale,right*scale);
        } else {
            owner.stats.virtualFrames+=t.voice.Mix(stereo,frames,0,0);
        }
        if (t.voice.Failed()) ++owner.stats.readErrors;
        live|=t.voice.Playing();
    }
    if (!live) { Stop(false);return; }
    const float seconds=frames/float(WaveVoice::OutputRate);
    for (auto& p:controls) p.Advance(seconds);
}
} // namespace Moho::audio
