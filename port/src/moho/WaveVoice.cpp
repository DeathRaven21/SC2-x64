#include "WaveVoice.h"
#include <algorithm>
#include <cmath>

namespace Moho::audio {

bool WaveVoice::Start(AudioBank& source,size_t wave,bool loop) {
    if (wave>=source.Samples().size()) return false;
    const auto& s=source.Samples()[wave];
    pcm.resize(std::min(s.frames,4097u)*s.channels);
    bank=&source;
    index=wave;
    phase=0;
    step=uint64_t(s.rate)<<16;
    first=cached=0;
    looping=loop;
    failed=false;
    active=true;
    return true;
}

bool WaveVoice::Rate(double multiplier) {
    if (!active || !std::isfinite(multiplier) || multiplier<=0 || multiplier>64) return false;
    auto rate=std::llround(multiplier*(uint64_t(bank->Samples()[index].rate)<<16));
    if (!rate) return false;
    step=uint64_t(rate);
    return true;
}

bool WaveVoice::Fetch(uint32_t frame,Stereo& sample) {
    const auto& s=bank->Samples()[index];
    if (frame<first || frame-first>=cached) {
        first=frame;
        cached=std::min<uint32_t>(s.frames-frame,uint32_t(pcm.size()/s.channels));
        if (!bank->Read(index,first,cached,pcm.data())) {
            active=false;
            failed=true;
            return false;
        }
    }
    auto* data=pcm.data()+(frame-first)*s.channels;
    sample={data[0]/32768.f,data[s.channels-1]/32768.f};
    return true;
}

unsigned WaveVoice::Mix(float* out,unsigned frames,float left,float right) {
    if (!active || !out || !std::isfinite(left) || !std::isfinite(right)) return 0;
    const auto& s=bank->Samples()[index];
    const uint64_t start=uint64_t(s.loopFirst)*one;
    const uint32_t limit=looping?s.loopLast+1:s.frames;
    const uint64_t end=uint64_t(limit)*one;
    unsigned n=0;
    while (n<frames) {
        // A muted or virtual channel keeps its exact source position and
        // completion time without consuming bank IO or mixing samples.
        if (left!=0 || right!=0) {
            const uint32_t frame=Frame();
            Stereo a;
            if (!Fetch(frame,a)) break;
            const auto sub=phase%one;
            if (sub && (frame+1<limit || looping)) {
                Stereo b;
                if (!Fetch(frame+1<limit?frame+1:s.loopFirst,b)) break;
                const auto fraction=float(double(sub)/one);
                a.left+=(b.left-a.left)*fraction;
                a.right+=(b.right-a.right)*fraction;
            }
            out[0]+=a.left*left;
            out[1]+=a.right*right;
        }
        out+=2;
        ++n;
        phase+=step;
        if (phase>=end) {
            if (!looping) {
                phase=end;
                active=false;
                break;
            }
            phase=start+(phase-end)%(end-start);
        }
    }
    return n;
}

} // namespace Moho::audio
