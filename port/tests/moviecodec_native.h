#pragma once
#include "MovieCodec.h"
#include <cstdlib>

namespace movie64 {
struct FileHost : Moho::MovieFileHost {
    void SetPriority(int) override {}
    void* OpenRead(const char*) override { std::abort(); }
    bool Close(void*) override { std::abort(); }
    bool Read(void*,void*,std::uint32_t,std::uint32_t&) override { std::abort(); }
    std::uint32_t Seek(void*,std::int32_t,unsigned) override { std::abort(); }
    std::uint64_t Size(void*) override { std::abort(); }
};
struct Decoder : Moho::MovieCodec {
    void SetMode(unsigned) override {}
    void SetFile(const char*) override {}
    void SetMemory(const char*,unsigned) override {}
    void BeginHeader() override {}
    void Pump() override {}
    int Decode() override { return 0; }
    int Info(Moho::MovieInfo&) override { return 1; }
    unsigned Status() const override { return Stopped; }
    void Prepare() override {}
    void AudioTrack(int) override {}
    void SubtitleTrack(int) override {}
    void Subtitle(char*,unsigned) override {}
    void SetPlayMode(unsigned) override {}
    void Start() override {}
    void Pause(bool) override {}
    void Stop() override {}
    void Update() override {}
    int FrameReady() override { return 0; }
    void SkipFrame() override {}
    void CopyFrame(const std::array<Moho::MoviePlane,3>&) override {}
};
struct Host : Moho::MovieCodecHost {
    FileHost disk;
    Moho::MovieFileQueue queue{disk,Moho::MovieFileQueue::Mode::Manual};
    void SetErrorSink(ErrorSink) override {}
    void Error(const char*,unsigned,unsigned) override {}
    void Initialize(const Moho::MovieAllocator&) override {}
    unsigned WorkSize(unsigned) override { return 128; }
    void Begin(unsigned,void*,unsigned) override {}
    void Start() override {}
    void Stop() override {}
    void Shutdown() override {}
};
} // namespace movie64
