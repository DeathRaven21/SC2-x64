#include "UsmVideo.h"
#include "UsmAudio.h"
#include "UsmSubtitles.h"
#include "Disk.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <mutex>
#include <vector>

#include "UsmDct.h"

#define PLM_SOFDEC_DEQUANTIZE Moho::usm::Dequantize
#define PLM_SOFDEC_IDCT Moho::usm::InverseDCT
#define PLM_SOFDEC_DC Moho::usm::DC
#define PL_MPEG_IMPLEMENTATION
#include <pl_mpeg.h>
#undef PLM_SOFDEC_DC
#undef PLM_SOFDEC_IDCT
#undef PLM_SOFDEC_DEQUANTIZE

namespace Moho {
namespace {
using Byte=std::uint8_t;
unsigned Big16(const Byte* p) { return unsigned(p[0])*256+p[1]; }
unsigned Big32(const Byte* p) { return Big16(p)*65536u+Big16(p+2); }

// Offsets in @UTF are relative to the first byte after the length word.
// Only first-row unsigned integer fields are needed by the media headers.
struct Header {
    const Byte* p;
    std::size_t size;
    unsigned Read(const char* key,unsigned fallback=0) const {
        if (size<24 || !Big32(p+20)) return fallback;
        const std::size_t rows=Big16(p+2),strings=Big32(p+4),count=Big16(p+16);
        const std::size_t end=rows+Big16(p+18);
        if (rows<24 || end>strings || strings>size) return fallback;
        constexpr unsigned width[]={1,1,2,2,4,4,8,8,4,8,4,8,16,0,0,0};
        std::size_t at=24,row=rows,length=std::strlen(key);
        for (std::size_t i=0;i<count && at+5<=rows;++i) {
            unsigned storage=p[at]>>4,type=p[at]&15,bytes=width[type];
            std::size_t name=strings+Big32(p+at+1);
            at+=5;
            if (name>=size || !bytes) break;
            std::size_t pos;
            if (storage==3) {
                pos=at;
                at+=bytes;
                if (at>rows) break;
            } else if (storage==5) {
                pos=row;
                row+=bytes;
                if (row>end) break;
            } else if (storage==1) continue;
            else break;
            if (type<=5 && size-name>length && !std::memcmp(p+name,key,length+1)) {
                if (bytes==1) return p[pos];
                return bytes==2?Big16(p+pos):Big32(p+pos);
            }
        }
        return fallback;
    }
};

struct Video {
    std::vector<Byte> stream;
    std::unique_ptr<plm_video_t,decltype(&plm_video_destroy)> reader{nullptr,plm_video_destroy};
    MovieInfo info{};
    UsmSubtitles subtitles;

    plm_frame_t* Decode(unsigned delivered) {
        auto* v=reader.get();
        if (auto* frame=plm_video_decode(v)) return frame;
        // In display order the last P-picture follows the last B-picture.
        // The bundled decoder normally flushes the delayed reference only
        // when the final *coded* picture is I/P. Some PC movies end in B.
        if (delivered+1==info.frames && plm_video_has_ended(v) &&
            v->has_reference_frame && !v->assume_no_b_frames &&
            v->picture_type==PLM_VIDEO_PICTURE_TYPE_B) {
            v->has_reference_frame=false;
            v->frame_backward.time=v->time;
            v->time=double(++v->frames_decoded)/v->framerate;
            return &v->frame_backward;
        }
        return nullptr;
    }

    bool Open(const Byte* data,std::size_t size,UsmAudio& audio) {
        if (!data || size<32 || std::memcmp(data,"CRID",4)) return false;
        unsigned precision=8,frames=0,packets=0,rateMilli=0;
        std::size_t first=0;
        stream.reserve(size);
        while (first<size) {
            if (size-first<24) return false;
            const auto* part=data+first;
            const std::size_t bytes=Big32(part+4),offset=part[9],padding=Big16(part+10);
            if (bytes<16 || bytes>size-first-8 || offset<16 || offset+padding>bytes) return false;
            first+=8+bytes;
            auto* payload=part+8+offset;
            const auto n=bytes-offset-padding;
            if (!std::memcmp(part,"@SBT",4)) {
                // An invalid optional caption must not prevent video playback.
                if (part[15]==0) subtitles.Add(payload,n);
                continue;
            }
            if (audio.Enabled() && !std::memcmp(part,"@SFA",4)) {
                const unsigned id=part[12];
                if (part[15]==0) audio.Data(id,payload,n);
                else if (part[15]==1) {
                    if (n<8 || std::memcmp(payload,"@UTF",4) || Big32(payload+4)>n-8)
                        audio.Reject(id);
                    else {
                        Header table{payload+8,Big32(payload+4)};
                        audio.Header(id,table.Read("sampling_rate"),table.Read("num_channels"),
                                     table.Read("total_samples"));
                    }
                } else if (part[15]>3) audio.Reject(id);
                continue;
            }
            if (std::memcmp(part,"@SFV",4) || part[12]) continue;
            switch (part[15]&3) {
            case 0:
                stream.insert(stream.end(),payload,payload+n);
                ++packets;
                break;
            case 1:
                if (n<8 || std::memcmp(payload,"@UTF",4) || Big32(payload+4)>n-8) return false;
                Header table{payload+8,Big32(payload+4)};
                precision=table.Read("mpeg_dcprec",8);
                frames=table.Read("total_frames");
                // USM presentation timestamps can differ from the MPEG
                // sequence rate. PH_Brain schedules 240 frames over 20 s.
                const unsigned n=table.Read("framerate_n"),d=table.Read("framerate_d");
                if (n && d) {
                    const auto rate=(std::uint64_t(n)*1000+d/2)/d;
                    if (rate<=~0u) rateMilli=unsigned(rate);
                }
                break;
            }
        }
        audio.Finish();
        if (stream.empty() || precision<8 || precision>11 || !packets) return false;
        auto* buffer=plm_buffer_create_with_memory(stream.data(),stream.size(),0);
        if (!buffer) return false;
        reader.reset(plm_video_create_with_buffer(buffer,1));
        if (!reader || !plm_video_has_header(reader.get())) return false;
        plm_video_set_dc_precision(reader.get(),int(precision));
        info.width=unsigned(plm_video_get_width(reader.get()));
        info.height=unsigned(plm_video_get_height(reader.get()));
        info.rateMilli=rateMilli ? rateMilli :
            unsigned(std::lround(plm_video_get_framerate(reader.get())*1000));
        info.frames=frames?frames:packets;
        info.tracks=1;
        return info.rateMilli && info.width && info.height && !(info.width%2 || info.height%2);
    }
};

// One decoded frame may be waiting for the display thread. Its planes
// belong to pl_mpeg, so the worker cannot reuse them until CopyFrame or
// SkipFrame releases them. The last frame stays visible for its duration.
class Codec final : public MovieCodec {
    MovieSystemTimer& clock;
    UsmAudio audio;
    int channel=0,subtitle=-1;
    Video video;
    std::string path;
    const Byte* memory=nullptr;
    unsigned length=0;
    mutable std::mutex mutex;
    State state=Stopped;
    plm_frame_t* next=nullptr;
    unsigned delivered=0;
    MovieTime time{};
    std::uint64_t origin=0,pausePosition=0;
    bool paused=false;

    MovieTime Elapsed() {
        auto now=clock.Time();
        now.count=now.count>=origin ? now.count-origin : 0;
        return now;
    }

    bool Due(unsigned frame) const {
        // Compare before division. On a 44.1 kHz clock, frame 59 at
        // exactly 86730 samples otherwise rounds down to 58.99999999999999.
        return state==Playing && !paused &&
            static_cast<long double>(time.count)*video.info.rateMilli>=
            static_cast<long double>(frame)*time.frequency*1000;
    }
    void Advance() {
        next=nullptr;
        ++delivered;
    }
public:
    Codec(MovieSystemTimer& timer,MovieSound& sound):clock(timer),audio(sound) {}
    void SetMode(unsigned) override {}
    void SetFile(const char* name) override { path=name?name:""; }
    void SetMemory(const char* data,unsigned size) override {
        memory=reinterpret_cast<const Byte*>(data);
        length=size;
    }
    void BeginHeader() override {
        bool ok=false;
        if (memory) ok=video.Open(memory,length,audio);
        else if (!path.empty()) {
            auto bytes=DISK_CopyFile(path.c_str());
            ok=video.Open(reinterpret_cast<const Byte*>(bytes.mBegin),bytes.Size(),audio);
        }
        state=ok?Ready:Error;
    }
    int Info(MovieInfo& info) override {
        info=video.info;
        return state==Ready?1:0;
    }
    void Pump() override {}
    unsigned Status() const override { std::lock_guard lock(mutex);return state; }
    void Prepare() override {}
    void AudioTrack(int id) override {
        // CMovie selects before Prepare. A later choice applies on restart.
        std::lock_guard lock(mutex);
        channel=id;
    }
    void SubtitleTrack(int id) override {
        std::lock_guard lock(mutex);
        subtitle=id;
    }
    void Subtitle(char* data,unsigned size) override {
        std::lock_guard lock(mutex);
        const bool visible=state==Playing && delivered;
        video.subtitles.Copy(visible?subtitle:-1,visible?delivered-1:0,video.info.rateMilli,data,size);
    }
    void SetPlayMode(unsigned) override {}
    void Start() override {
        std::lock_guard lock(mutex);
        if (!video.reader) { state=Error;return; }
        if (state!=Ready) plm_video_rewind(video.reader.get());
        audio.Start(channel);
        clock.Start();
        clock.Pause(0);
        // MovieSystemTimer retains its last sample across segments. Rebase
        // both streams so a restart never inherits the old presentation time.
        origin=clock.Time().count;
        next=nullptr;
        paused=false;
        delivered=0;
        time={};
        state=Playing;
    }
    void Pause(bool value) override {
        std::lock_guard lock(mutex);
        if (state!=Playing || value==paused) return;
        clock.Pause(value?1:0);
        if (value) pausePosition=Elapsed().count;
        else {
            auto now=clock.Time().count;
            origin=now>=pausePosition ? now-pausePosition : 0;
        }
        audio.Pause(value);
        paused=value;
    }
    void Stop() override {
        std::lock_guard lock(mutex);
        audio.Stop();
        clock.Stop();
        state=Stopped;
        next=nullptr;
    }
    int Decode() override {
        std::lock_guard lock(mutex);
        if (state!=Playing || paused || next || delivered>=video.info.frames) return 0;
        next=video.Decode(delivered);
        if (!next) { state=Error;return 0; }
        // Decode every reference picture, but do not wait for the window
        // to present a frame whose entire interval has already elapsed.
        // Keep the first and last frames and release the lock between
        // pictures so pause and stop can interrupt catch-up.
        if (delivered && delivered+1<video.info.frames && time.frequency && Due(delivered+1))
            Advance();
        return 1;
    }
    void Update() override {
        std::lock_guard lock(mutex);
        if (state==Error) audio.Stop();
        if (state!=Playing || paused) return;
        const auto now=audio.Update(Elapsed());
        if (now.frequency) time=now;
        if (delivered==video.info.frames && Due(delivered)) {
            audio.Stop();
            state=Ended;
        }
    }
    int FrameReady() override {
        std::lock_guard lock(mutex);
        return next && Due(delivered);
    }
    void SkipFrame() override {
        std::lock_guard lock(mutex);
        if (next) Advance();
    }
    void CopyFrame(const std::array<MoviePlane,3>& planes) override {
        std::lock_guard lock(mutex);
        if (!next) return;
        const plm_plane_t* src[]={&next->y,&next->cb,&next->cr};
        for (unsigned i=0;i<3;++i) {
            const auto w=video.info.width/(i?2:1),h=video.info.height/(i?2:1);
            const auto& p=planes[i];
            if (!p.pixels || p.pitch<w || h>p.bytes/p.pitch ||
                src[i]->width<w || src[i]->height<h) continue;
            for (unsigned y=0;y<h;++y)
                std::memcpy(static_cast<Byte*>(p.pixels)+p.pitch*y,src[i]->data+src[i]->width*y,w);
        }
        Advance();
    }
};

class VideoHost final : public MovieCodecHost {
    ErrorSink errors;
public:
    void SetErrorSink(ErrorSink sink) override { errors=std::move(sink); }
    void Error(const char* message,unsigned,unsigned) override {
        if (message) std::fprintf(stderr,"USM video: %s",message);
    }
    void Initialize(const MovieAllocator&) override {}
    unsigned WorkSize(unsigned) override { return 0; }
    void Begin(unsigned,void*,unsigned) override {}
    void Start() override {}
    void Stop() override {}
    void Shutdown() override {}
    std::unique_ptr<MovieCodec> Create(MovieFile&,MovieSystemTimer& timer,MovieSound& sound) override {
        return std::make_unique<Codec>(timer,sound);
    }
};
} // namespace

std::unique_ptr<MovieCodecHost> CreateUsmVideoHost() { return std::make_unique<VideoHost>(); }
} // namespace Moho
