#pragma once
#include "MauiControl.h"
#include <functional>
#include <memory>

namespace Moho {
class CommandLine;
struct ID3DTextureSheet;

// The media host supplies one independent player per successful allocation.
// Plane indices 0, 1 and 2 are the Y, U and V sheets in shader binding order.
struct IMauiMoviePlayer {
    virtual ~IMauiMoviePlayer()=default;
    virtual bool Open(const char*,bool,int,int)=0;
    virtual void Play(int)=0;
    virtual void Pause(bool)=0;
    virtual void Restart()=0;
    virtual void Stop()=0;
    virtual bool IsLoaded() const=0;
    virtual bool IsFinished() const=0;
    virtual void Update(bool)=0;
    virtual int Width() const=0;
    virtual int Height() const=0;
    virtual int GetNumFrames() const=0;
    virtual float GetFrameRate() const=0;
    virtual const std::string& Subtitle() const=0;
    virtual std::shared_ptr<ID3DTextureSheet> Plane(unsigned)=0;
};

struct MauiMovieHost {
    const CommandLine* commandLine=nullptr;
    std::function<std::unique_ptr<IMauiMoviePlayer>()> create;
};

class CMauiMovie final : public CMauiControl {
public:
    CMauiMovie(const LuaObject&,CMauiControl*,MauiMovieHost*);                  // 0x9a9650
    ~CMauiMovie() override;                                                    // 0x9a9760
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x9a94d0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9a94f0
    void OnFrame(float) override;                                             // 0x9a9a70
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9a9ba0
    void Pause(bool) override;                                                // 0x9a9de0
    void Dump() override;                                                     // 0x9a9e60

    bool Set(const char*);                                                    // 0x9a9880
    void Play();                                                              // 0x9a99f0
    void Stop();                                                              // 0x9a9a20
    void Loop(bool value) { mLoop=value; }                                     // 0x9a9a40
    bool IsLoaded() const { return mMovie && mMovie->IsLoaded(); }              // 0x9a9a50
    int GetNumFrames() const { return mMovie?mMovie->GetNumFrames():0; }        // 0x9a9dc0
    float GetFrameRate() const { return mMovie?mMovie->GetFrameRate():0; }      // 0x9a9dd0

    std::unique_ptr<IMauiMoviePlayer> mMovie;                                  // +0x130
    bool mPlaying=false,mLoop=false,mStopped=false,mPaused=false;              // +0x134
    std::string mSubtitle;                                                    // +0x138
    MauiLazyVar mMovieWidth,mMovieHeight;                                      // +0x154,+0x168
private:
    void Notify(const char* method,const LuaObject& arg={});
    MauiMovieHost* mHost; // borrowed for the lifetime of the control
};

void MAUI_RegisterMovieMethods(lua_State*,MauiMovieHost* host=nullptr);
} // namespace Moho
