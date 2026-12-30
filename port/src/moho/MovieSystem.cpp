#include "MovieSystem.h"
#include "D3DDevice.h"
#include "Disk.h"
#include "MovieMixer.h"
#include "Path.h"
#include "SimPrecision.h"
#include <algorithm>
#include <thread>

namespace Moho {
void MovieSystem::UseMixer(audio::MovieOutput* mixer,const CommandLine* options) {
    runtime.audio=[this,mixer,options] { return MovieMixer::Create(runtime.Active(),mixer,options); };
}
MauiMovieHost MovieSystem::Maui(const CommandLine* args) { // 0xa73220
    return {args,[this]{ return std::make_unique<CMovie>(*this); }};
}
CD3DDevice& MovieSystem::Device() const { return device?*device:CD3DDevice::Get(); }
ID3DDeviceResources* MovieSystem::Resources() const { return resources?resources:Device().GetResources(); }
void MovieSystem::WaitForMovie() const {
    if (idle) idle();
    else std::this_thread::yield();
}

std::string MovieSystem::Resolve(const char* name) const {
    std::string path=PATH_ChangeExtension(name,"usm");
    if (path.empty()) return {};
    if (resolve) return resolve(path.c_str());
    auto* disk=DISK_GetFileSystem();
    return disk ? disk->Resolve(path.c_str()) : std::string{};
}

float MovieSystem::Duration(const char* name) { // 0xa73280
    if (!runtime.Active()) return 0;
    auto path=Resolve(name);
    if (path.empty()) return 0;
    MovieDecoder decoder;
    if (!decoder.Open(runtime,path.c_str())) return 0;
    MovieInfo info{};
    decoder->Info(info);
    decoder->Stop();
    while (decoder->Status()!=MovieCodec::Stopped) {
        decoder->Pump();
        decoder->Decode();
    }
    decoder.Close();
    if (!info.tracks) return 0;
    // The PC player and simulation round the rate to single precision
    // before division. GetMovieDuration for PH_Brain is one float below
    // 20 seconds. The standalone codec harness retains the x87 product.
    if (device || SimPrecision::Single()) {
        const float fps=float(info.rateMilli)*.001f;
        return float(info.frames)/fps;
    }
    return float(static_cast<long double>(info.frames)/(static_cast<long double>(info.rateMilli)*.001f));
}

CMovie::CMovie(MovieSystem& system) : mSystem(system) { // 0xa71c70
    mSystem.Device().Subscribe(*this);
}
CMovie::~CMovie() { // 0xa71dc0
    Unlink();
    Close();
}

bool CMovie::Open(const char* name,bool stream,int subtitle,int audio) { // 0xa72370
    auto path=mSystem.Resolve(name);
    if (path.empty()) return false;
    if (mDecoder) Close();
    mPath=std::move(path);
    if (!stream)
        mData=mSystem.copy ? mSystem.copy(mPath.c_str()) : DISK_CopyFile(mPath.c_str());
    if (!mDecoder.Open(mSystem.runtime,mPath.c_str(),stream?nullptr:&mData)) {
        Close();
        return false;
    }
    MovieInfo info{};
    mDecoder->Info(info);
    if (!info.tracks) { Close(); return false; }
    auto& threads=mSystem.threads?*mSystem.threads:SystemMovieThreads();
    mWorker=std::make_unique<MovieWorker>(threads);
    mWorker->Start(mDecoder.Get(),stream ? 5 : 3);
    if (subtitle!=-1) {
        SetSubtitleTrack(subtitle);
        if (audio!=-1) mDecoder->AudioTrack(audio);
    }
    mDecoder->Prepare();
    mRate=float(static_cast<long double>(info.rateMilli)*.001f);
    mFrameCount=int(info.frames);
    mWidth=int(info.width);
    mHeight=int(info.height);
    auto* resources=mSystem.Resources();
    if (!resources || !mFrames.Create(*resources,mWidth,mHeight)) { Close(); return false; }
    for (;;) {
        mDecoder->Pump();
        unsigned state=mDecoder->Status();
        if (state==MovieCodec::Ready) break;
        if (state==MovieCodec::Error) { Close(); return false; }
        mSystem.WaitForMovie();
    }
    mText.fill(0);
    mLoaded=true;
    mFrames.Begin();
    return true;
}

void CMovie::Close() { // 0xa72720
    Stop();
    mWorker.reset();
    mDecoder.Close();
    mData={};
    mFrames.Clear();
    mLoaded=false;
}

void CMovie::Play(int mode) { // 0xa72870
    if (!mDecoder || mDecoder->Status()==MovieCodec::Playing) return;
    mDecoder->SetPlayMode(static_cast<unsigned char>(mode));
    mDecoder->Start();
    while (!mFrames.Received()) {
        if (!Advance(true)) break;
        mSystem.WaitForMovie();
    }
}

void CMovie::Pause(bool flag) { // 0xa728e0
    if (mDecoder) mDecoder->Pause(flag);
}

void CMovie::Restart() { // 0xa72910
    Stop();
    if (!mDecoder) return;
    if (mWorker) mWorker->Start(mDecoder.Get(),mData.mBegin ? 3 : 5);
    mDecoder->Start();
    mDecoder->Pause(false);
}

void CMovie::Stop() { // 0xa72980
    if (mDecoder) mDecoder->Stop();
    if (mFrames.Lost()) {
        if (mWorker) mWorker->Stop();
        return;
    }
    while (!IsFinished()) {
        Update(false);
        mSystem.WaitForMovie();
    }
}

bool CMovie::IsFinished() const { // 0xa729e0
    if (!mDecoder || mDecoder->Status()==MovieCodec::Error) return true;
    if (mDecoder->Status()!=MovieCodec::Ended && mDecoder->Status()!=MovieCodec::Stopped) return false;
    return !mWorker || !mWorker->Active();
}

void CMovie::Update(bool present) { Advance(present); }

bool CMovie::Advance(bool present) { // 0xa72a60
    if (!mDecoder || mFrames.Lost()) return false;
    mDecoder->Update();
    mDecoder->Pump();
    if (mDecoder->Status()==MovieCodec::Ended || mDecoder->Status()==MovieCodec::Stopped) {
        if (!mWorker) return false;
        mWorker->Stop();
        if (!mWorker->Active()) return false;
    } else if (mDecoder->Status()==MovieCodec::Error) {
        mDecoder->Stop();
        if (mWorker) mWorker->Stop();
        return false;
    }
    if (mSystem.beforeFrames) mSystem.beforeFrames();
    while (mDecoder->FrameReady()==1) {
        auto* resources=present ? mSystem.Resources() : nullptr;
        if (resources) mFrames.Upload(*resources,*mDecoder.Get());
        else mDecoder->SkipFrame();
    }
    return true;
}

void CMovie::SetSubtitleTrack(int track) { // 0xa72b90
    if (mDecoder) mDecoder->SubtitleTrack(track);
}

const std::string& CMovie::Subtitle() const { // 0xa72bb0
    if (mDecoder) {
        mDecoder->Subtitle(mText.data(),unsigned(mText.size()));
        mSubtitle.assign(mText.begin(),std::find(mText.begin(),mText.end(),'\0'));
    }
    return mSubtitle;
}

void CMovie::OnDeviceEvent(const SD3DDeviceEvent& event) { // 0xa72fe0
    if (!mFrames.DeviceEvent(event,mSystem.Resources(),mWidth,mHeight)) Close();
}
} // namespace Moho
