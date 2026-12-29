#include "UsmAudio.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace Moho {
namespace {
using Byte=std::uint8_t;
unsigned U16(const Byte* p) { return unsigned(p[0])*256u+p[1]; }
unsigned U32(const Byte* p) { return U16(p)*65536u+U16(p+2); }
int S16(const Byte* p) {
    int value=int(U16(p));
    return value>=32768 ? value-65536 : value;
}
struct History { int recent=0,older=0; };
constexpr unsigned BlockBytes=18,BlockSamples=32;
} // namespace

struct UsmAudio::Stream {
    unsigned rate,channels,samples;
    std::size_t expected;
    std::vector<Byte> data;
    History initial[2]{},history[2]{};
    int first=0,second=0;
    bool header=false,ready=false,catchingUp=false;
    unsigned position=0,bufferFrames=0;
    std::uint64_t correction=0;

    Stream(unsigned rate,unsigned channels,unsigned samples)
        : rate(rate),channels(channels),samples(samples),
          expected(((std::size_t(samples)+BlockSamples-1)/BlockSamples)*BlockBytes*channels) {}

    bool Append(const Byte* p,std::size_t n) {
        if (!p || ready) return false;
        if (!header) {
            // Accept only the plain, interleaved type 3 ADX v4 carried by
            // the PC movies. Unsupported tracks never reach the renderer.
            if (n<20 || U16(p)!=0x8000 || p[19]!=0) return false;
            unsigned start=U16(p+2)+4;
            if (p[4]!=3 || p[5]!=BlockBytes || p[6]!=4 || p[7]!=channels ||
                U32(p+8)!=rate || U32(p+12)!=samples || p[18]!=4 ||
                start<24+4*channels+6 || start>n || std::memcmp(p+start-6,"(c)CRI",6)) return false;
            unsigned cutoff=U16(p+16);
            if (!cutoff || cutoff>=rate/2) return false;
            const double a=std::sqrt(2.)-std::cos(6.283185307179586*cutoff/rate);
            const double b=std::sqrt(2.)-1.;
            const double c=(a-std::sqrt((a+b)*(a-b)))/b;
            first=int(8192.*c);
            second=int(-4096.*c*c);
            for (unsigned i=0;i<channels;++i)
                initial[i]={S16(p+24+4*i),S16(p+26+4*i)};
            header=true;
            p+=start;
            n-=start;
        }
        // Keep only compressed data and at most one end block. Never
        // allocate according to a sample count supplied by an input file.
        if (n>expected+BlockBytes-data.size()) return false;
        data.insert(data.end(),p,p+n);
        return true;
    }

    bool Complete() {
        if (!header || data.size()<expected) return false;
        if (data.size()!=expected &&
            (data.size()!=expected+BlockBytes || U16(data.data()+expected)!=0x8001)) return false;
        for (std::size_t i=0;i<expected;i+=BlockBytes)
            if (data[i]&0x80) return false;
        ready=true;
        return true;
    }

    void Rewind() {
        position=0;
        catchingUp=false;
        for (unsigned ch=0;ch<channels;++ch) history[ch]=initial[ch];
    }

    // The PCM loop at 0xfbda70 sums both products before the 12-bit
    // arithmetic shift. Saturation occurs before updating the predictor.
    void Advance(unsigned count,float* const* planes) {
        unsigned written=0;
        while (written<count) {
            unsigned inBlock=position%BlockSamples;
            unsigned take=std::min(count-written,BlockSamples-inBlock);
            auto* pair=data.data()+std::size_t(position/BlockSamples)*channels*BlockBytes;
            for (unsigned ch=0;ch<channels;++ch) {
                auto* block=pair+ch*BlockBytes;
                int scale=int(U16(block))+1;
                auto& h=history[ch];
                for (unsigned j=0;j<take;++j) {
                    unsigned index=inBlock+j;
                    int code=block[2+index/2];
                    int value=(index&1)?code&15:code>>4;
                    if (value>=8) value-=16;
                    int prediction=(first*h.recent+second*h.older)>>12;
                    int sample=std::clamp(prediction+value*scale,-32768,32767);
                    h.older=h.recent;
                    h.recent=sample;
                    if (planes) planes[ch][written+j]=float(sample)*(1.f/32768.f);
                }
            }
            written+=take;
            position+=take;
        }
    }
};

UsmAudio::UsmAudio(MovieSound& output):mSound(output) {}
UsmAudio::~UsmAudio() { Stop(); }

void UsmAudio::Reject(unsigned id) {
    if (id>=mTracks.size()) return;
    mRejected[id]=true;
    mTracks[id].reset();
}

void UsmAudio::Header(unsigned id,unsigned rate,unsigned channels,unsigned samples) {
    if (id>=mTracks.size() || mRejected[id]) return;
    if (mTracks[id] || rate<8000 || rate>96000 || !samples || (channels!=1 && channels!=2))
        return Reject(id);
    mTracks[id]=std::make_unique<Stream>(rate,channels,samples);
}

void UsmAudio::Data(unsigned id,const Byte* p,std::size_t n) {
    if (id>=mTracks.size() || mRejected[id]) return;
    if (!mTracks[id] || !mTracks[id]->Append(p,n)) Reject(id);
}

void UsmAudio::Finish() {
    for (unsigned i=0;i<mTracks.size();++i)
        if (mTracks[i] && !mTracks[i]->Complete()) Reject(i);
}

void UsmAudio::Start(int channel) {
    Stop();
    if (channel<0 || unsigned(channel)>=mTracks.size()) return;
    auto* track=mTracks[unsigned(channel)].get();
    if (!track || !track->ready || !mSound.Open(0,track->channels,track->rate)) return;
    track->Rewind();
    track->bufferFrames=mSound.BufferFrames();
    track->correction=0;
    mVideoSample=0;
    mPlaying=track;
    mSound.SetSamples(Render,this);
    mSound.Start();
}

void UsmAudio::Pause(bool paused) {
    if (mPlaying) mSound.Pause(paused?1:0);
}

MovieTime UsmAudio::Update(MovieTime video) {
    if (!mPlaying || !video.frequency) return video;
    if (mPlaying->bufferFrames) {
        // A display reset can suppress window ticks for over half a second.
        // The system timer discards that interval, but the voice keeps playing.
        // Even a completely full queue cannot contain more than bufferFrames
        // unplayed samples. Advance only to that safe lower bound. Preserve the
        // correction so the video clock keeps running after the track ends.
        auto mixed=mSound.RenderedFrames();
        if (mixed>mPlaying->bufferFrames) {
            auto played=mixed-mPlaying->bufferFrames;
            auto minimum=static_cast<std::uint64_t>(
                static_cast<long double>(played)*video.frequency/mPlaying->rate);
            if (minimum>video.count)
                mPlaying->correction=std::max(mPlaying->correction,minimum-video.count);
        }
        video.count+=mPlaying->correction;
        return video;
    }
    auto position=static_cast<long double>(video.count)*mPlaying->rate/video.frequency;
    mVideoSample=position>=mPlaying->samples?mPlaying->samples:unsigned(position);
    return video;
}

void UsmAudio::Stop() {
    if (!mPlaying) return;
    mSound.Stop();
    mSound.Close();
    mSound.SetSamples(nullptr,nullptr);
    mPlaying=nullptr;
}

std::uint32_t UsmAudio::Render(void* value,unsigned channels,float* const* planes,unsigned frames) {
    return static_cast<UsmAudio*>(value)->Read(channels,planes,frames);
}

unsigned UsmAudio::Read(unsigned channels,float* const* planes,unsigned frames) {
    if (!planes || !frames) return 0;
    for (unsigned ch=0;ch<channels;++ch) {
        if (!planes[ch]) return 0;
        std::fill_n(planes[ch],frames,0.f);
    }
    if (!mPlaying) return 0;
    auto& track=*mPlaying;
    if (channels<track.channels || track.position>=track.samples) return 0;
    // Hardware requests only the blocks it has consumed. Do not starve
    // it or skip dialogue while the window is busy resetting the display.
    if (track.bufferFrames) {
        unsigned count=std::min(frames,track.samples-track.position);
        track.Advance(count,planes);
        return count;
    }
    // A free-running pull client still needs a bounded lead and seek.
    unsigned target=mVideoSample.load();
    const auto lead=4ull*std::max(frames,512u);
    if (track.position<target && (track.catchingUp || target-track.position>lead)) {
        // Preserve ADX history across a missed interval, with bounded work
        // on any one callback. Never play old dialogue late after a stall.
        track.catchingUp=true;
        track.Advance(std::min(8192u,target-track.position),nullptr);
        if (track.position<target) return 0;
    }
    track.catchingUp=false;
    auto limit=std::min<std::uint64_t>(track.samples,target+lead);
    if (track.position>=limit) return 0;
    unsigned count=std::min(frames,unsigned(limit-track.position));
    track.Advance(count,planes);
    return count;
}
} // namespace Moho
