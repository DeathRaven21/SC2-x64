#pragma once
#include "D3DDeviceHost.h"
#include "LuaBinder.h"
#include "MauiMovie.h"
#include "MovieCodec.h"
#include <array>
#include <functional>
#include <string>

namespace Moho {
namespace audio { struct MovieOutput; }

// The runtime outlives the UI state and all players created through Maui().
// All optional service pointers are borrowed. The defaults use the game's
// virtual file system, device dispatcher and thread scheduler.
class MovieSystem {
public:
    MovieRuntime runtime;
    CD3DDevice* device=nullptr;
    ID3DDeviceResources* resources=nullptr;
    MovieThreadHost* threads=nullptr;
    std::function<std::string(const char*)> resolve;
    std::function<gpg::MemBuffer<char>(const char*)> copy;
    std::function<void()> idle,beforeFrames;

    void UseMixer(audio::MovieOutput*,const CommandLine*);
    MauiMovieHost Maui(const CommandLine* args=nullptr);
    float Duration(const char* name);
    CD3DDevice& Device() const;
    ID3DDeviceResources* Resources() const;
    std::string Resolve(const char* name) const;
    void WaitForMovie() const;
};

class CMovie final : public IMauiMoviePlayer, private D3DDeviceListener {
public:
    explicit CMovie(MovieSystem&);
    ~CMovie() override;

    bool Open(const char*,bool stream,int subtitle,int audio) override;
    void Close();
    void Play(int) override;
    void Pause(bool) override;
    void Restart() override;
    void Stop() override;
    bool IsLoaded() const override { return mLoaded; }
    bool IsFinished() const override;
    void Update(bool present) override;
    int Width() const override { return mWidth; }
    int Height() const override { return mHeight; }
    int GetNumFrames() const override { return mFrameCount; }
    unsigned FrameIndex() const { return mFrames.FrameIndex(); }
    float GetFrameRate() const override { return mRate; }
    void SetSubtitleTrack(int);
    const std::string& Subtitle() const override;
    MovieFrames::Sheet Plane(unsigned i) override { return mFrames.Plane(i); }
    void OnDeviceEvent(const SD3DDeviceEvent&) override;

private:
    bool Advance(bool present);
    MovieSystem& mSystem;
    bool mLoaded=false;
    MovieFrames mFrames;
    mutable std::array<char,1024> mText{};
    gpg::MemBuffer<char> mData;
    int mWidth=0,mHeight=0,mFrameCount=0;
    float mRate=0;
    std::string mPath;
    mutable std::string mSubtitle;
    MovieDecoder mDecoder;
    std::unique_ptr<MovieWorker> mWorker;
};

class MovieDurationBinding {
public:
    explicit MovieDurationBinding(LuaInitGroups&,MovieSystem* system=nullptr);
private:
    CScrLuaBinder mDuration;
};

} // namespace Moho
