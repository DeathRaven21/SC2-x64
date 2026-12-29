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

// The PC event runtime quantizes both listener projections before it
// chooses a pair of speakers. In particular, an off-axis vector and its
// projection onto the horizontal plane can round to different degrees.
int Azimuth(float ahead,float side) {
    const int f=int(std::clamp(ahead,-1.f,1.f)*256.f);
    const int r=int(std::clamp(side,-1.f,1.f)*256.f);
    const int sum=std::abs(f)+std::abs(r);
    if (!sum) return 0;
    const int lateral=std::abs(r)*1024+1;
    const int slope=(f*1024+(f<0?lateral:-lateral))/sum;
    // The original fixed-point turn uses 804 units per quarter circle.
    // Round a negative product down, including on hosts with a logical shift.
    const int product=slope*804;
    const int offset=product/1024-int(product<0 && product%1024);
    const int angle=((f<0?2412:804)-offset)*180/3216;
    return r<0 && angle?360-angle:angle;
}

struct Speaker { int degrees;unsigned index; };
template<size_t N>
void Between(WaveVoice::Route& out,int angle,const Speaker (&arc)[N]) {
    if (angle<arc[0].degrees) angle+=360;
    for (size_t i=1;i<N;++i) {
        const auto a=arc[i-1],b=arc[i];
        if (angle>=b.degrees) continue;
        const float t=float(angle-a.degrees)/float(b.degrees-a.degrees);
        out.gain[a.index]=std::sqrt(1.f-t);
        out.gain[b.index]=std::sqrt(t);
        return;
    }
}
void Pan(WaveVoice::Route& out,float ahead,float side) {
    // The Windows order is L, R, C, LFE, rear L/R, side L/R. The PC
    // position panner leaves the low-frequency channel to the device.
    if ((ahead==0 && side==0) || !std::isfinite(ahead) || !std::isfinite(side)) {
        const float level=std::sqrt(2.f)/(out.width==2?2:out.width-1);
        for (unsigned i=0;i<out.width;++i) if (i!=3) out.gain[i]=level;
        return;
    }
    static constexpr Speaker stereo[]={{90,1},{270,0},{450,1}};
    static constexpr Speaker five[]={{0,2},{45,1},{135,5},{225,4},{315,0},{360,2}};
    static constexpr Speaker seven[]={{0,2},{45,1},{90,7},{135,5},{225,4},{270,6},{315,0},{360,2}};
    const int angle=Azimuth(ahead,side);
    if (out.width==2) Between(out,angle,stereo);
    else if (out.width==6) Between(out,angle,five);
    else Between(out,angle,seven);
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
    fade={0,uint64_t(info.fadeInMs)*(WaveVoice::OutputRate/1000),1.f,false};
    ++owner.stats.starts;
    if (admitted && owner.playback && !owner.failed) {
        // A restarted handle can replace the same name in a single frame.
        if (!++owner.nextPlaybackId) ++owner.nextPlaybackId;
        playbackId=owner.nextPlaybackId;
        // The script for a click may load a scene before the render loop
        // gets another turn. Let the device hear the cue immediately. The
        // next ordinary publication still owns delivery of completions.
        if (owner.playback->Streaming() && info.IsInterface())
            owner.SubmitBlock(true);
        return;
    }
    if (admitted && !owner.playback) {
        // PC event start (0xdf5400, 0xdf2f10) picks a gain and pitch once
        // per trigger. Every layer, including later entries, shares them.
        // The external project renderer performs its own variation above.
        float pitch=info.pitch;
        levelScale=1;
        if (info.IsInterface()) {
            const float spread=Fraction(info.volumeSpread);
            if (spread>0) levelScale=(1.f-spread)+owner.Variation()*spread;
            if (info.pitchSpread>0)
                pitch+=4.f*(2.f*owner.Variation()-1.f)*Fraction(info.pitchSpread);
        }
        rate=std::exp2(double(pitch));
        for (const auto& layer:info.layers)
            for (const auto& region:layer.regions) tracks.emplace_back(layer,region);
    }
    if (tracks.empty()) Stop(true);
}
void EventMixer::Data::Instance::Stop(bool immediate) {
    if (!playing) return;
    if (!immediate && info.fadeOutMs) {
        if (!fade.release) {
            const float start=fade.Gain();
            fade={0,uint64_t(info.fadeOutMs)*(WaveVoice::OutputRate/1000),start,true};
        }
        return;
    }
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
        !track.voice.Rate(rate)) {
        track.voice.Stop();
        ++owner.stats.readErrors;
    }
}
WaveVoice::Route EventMixer::Data::Instance::Spatial(float& volumeScale) {
    WaveVoice::Route route;
    route.width=owner.outputSpeakers;
    route.spatial=info.Is3D();
    if (!route.spatial) {
        route.gain[0]=route.gain[1]=1.f;
        return route;
    }
    // An event without explicit 3D attributes still starts at world zero.
    const auto& a=owner.listener;
    const float x=position.x-a.x,y=position.y-a.y,z=position.z-a.z;
    const float distance=std::sqrt(x*x+y*y+z*z);
    if (auto* d=GetParameter("(distance)")) d->Set(distance);
    else if (distance>info.minDistance && distance>0)
        volumeScale*=distance>=info.maxDistance?0:info.minDistance/distance;
    const auto& f=owner.forward;
    const auto& u=owner.up;
    // Right-handed camera coordinates. North on screen is -Z when looking down.
    const float rx=f.y*u.z-f.z*u.y,ry=f.z*u.x-f.x*u.z,rz=f.x*u.y-f.y*u.x;
    const float rightLength=std::sqrt(rx*rx+ry*ry+rz*rz);
    const float frontLength=std::sqrt(f.x*f.x+f.y*f.y+f.z*f.z);
    if (distance>0 && rightLength>0 && frontLength>0) {
        const float dx=x/distance,dy=y/distance,dz=z/distance;
        Pan(route,(dx*f.x+dy*f.y+dz*f.z)/frontLength,(dx*rx+dy*ry+dz*rz)/rightLength);
    } else Pan(route,0,0);
    return route;
}
float EventMixer::Data::Instance::Level(const LayerInfo& layer) const {
    float gain=1;
    for (auto& curve:layer.curves) {
        if (curve.kind==12) gain*=Sample(curve,controls[curve.parameter].normalized);
    }
    return gain;
}
void EventMixer::Data::Instance::Mix(float* out,unsigned frames,unsigned& channels) {
    float level=volume*info.volume*levelScale*bus.Gain();
    auto route=Spatial(level);
    route.fade=fade;
    if (fade.release) frames=unsigned(std::min<uint64_t>(frames,fade.duration-fade.elapsed));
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
            t.voice.Mix(out,frames,route,level*scale);
        } else {
            owner.stats.virtualFrames+=t.voice.Mix(out,frames,route,0);
        }
        if (t.voice.Failed()) ++owner.stats.readErrors;
        live|=t.voice.Playing();
    }
    if (fade.duration) {
        fade.elapsed+=frames;
        if (fade.elapsed>=fade.duration) {
            if (fade.release) live=false;
            fade={};
        }
    }
    if (!live) { Stop(true);return; }
    const float seconds=frames/float(WaveVoice::OutputRate);
    for (auto& p:controls) p.Advance(seconds);
}
} // namespace Moho::audio
