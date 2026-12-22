#pragma once
#include "MovieFile.h"
#include "MovieFrames.h"
#include "MovieTimer.h"
#include "MovieWorker.h"
#include "gpg/MemBuffer.h"
#include <cstdint>
#include <functional>
#include <memory>

namespace Moho {

// The decoder owns interpretation of encoded data. The host fills the
// original header fields consumed by CMovie and publishes decoded frames.
struct MovieInfo {
    unsigned tracks=0,width=0,height=0,rateMilli=0,frames=0;
};
struct MovieCodec : MovieDecodeSource, MovieFrameSource {
    enum State : unsigned { Stopped=0, Ready=4, Playing=5, Ended=6, Error=7 };
    virtual void SetMode(unsigned)=0;
    virtual void SetFile(const char*)=0;
    virtual void SetMemory(const char*,unsigned)=0;
    virtual void BeginHeader()=0;
    virtual void Pump()=0;
    virtual int Info(MovieInfo&)=0;
    virtual unsigned Status() const=0;
    virtual void Prepare()=0;
    virtual void AudioTrack(int)=0;
    virtual void SubtitleTrack(int)=0;
    virtual void Subtitle(char* data,unsigned capacity)=0;
    virtual void SetPlayMode(unsigned)=0;
    virtual void Start()=0;
    virtual void Pause(bool)=0;
    virtual void Stop()=0;
    virtual void Update()=0;
    virtual int FrameReady()=0;
    virtual void SkipFrame()=0;
};

struct MovieAllocator {
    static void* Allocate(unsigned bytes,int alignment);
    static void Free(void*);
};

struct MovieCodecHost {
    virtual ~MovieCodecHost()=default;
    using ErrorSink=std::function<void(const char*,unsigned,unsigned)>;
    virtual void SetErrorSink(ErrorSink)=0;
    virtual void Error(const char*,unsigned,unsigned)=0;
    virtual void Initialize(const MovieAllocator&)=0;
    virtual unsigned WorkSize(unsigned slots)=0;
    virtual void Begin(unsigned slots,void* work,unsigned bytes)=0;
    virtual void Start()=0;
    virtual void Stop()=0;
    virtual void Shutdown()=0;
    virtual std::unique_ptr<MovieCodec> Create(MovieFile&,MovieSystemTimer&,MovieSound&)=0;
};

class MovieRuntime {
public:
    MovieRuntime()=default;
    MovieRuntime(const MovieRuntime&)=delete;
    MovieRuntime& operator=(const MovieRuntime&)=delete;
    ~MovieRuntime();
    bool Initialize(MovieCodecHost&);
    void Shutdown();
    bool Active() const { return bool(mContext); }
    // Optional overrides are borrowed through teardown of the last MovieDecoder.
    MovieFileQueue* files=nullptr;
    MovieCounter* clock=nullptr;
    MovieSound::Factory audio;
private:
    friend class MovieDecoder;
    struct Context {
        explicit Context(MovieCodecHost&);
        ~Context();
        MovieCodecHost& host;
        MovieAllocator allocator;
        std::unique_ptr<unsigned char[]> work;
    };
    std::unique_ptr<Context> mContext;
};

class MovieDecoder {
public:
    ~MovieDecoder() { Close(); }
    bool Open(MovieRuntime&,const char* path,const gpg::MemBuffer<char>* memory=nullptr);
    void Close();
    MovieCodec* Get() const { return mCodec.get(); }
    MovieCodec* operator->() const { return Get(); }
    explicit operator bool() const { return bool(mCodec); }
private:
    std::unique_ptr<MovieFile> mFile;
    std::unique_ptr<MovieSystemTimer> mTimer;
    std::unique_ptr<MovieSound> mSound;
    std::unique_ptr<MovieCodec> mCodec;
};

} // namespace Moho
