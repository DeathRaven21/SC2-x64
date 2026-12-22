#pragma once
#include "scenemovie_fixture.h"
#include "shape_batch.h"
#include "../src/moho/UISceneMovie.h"
#include "../src/moho/CommandLine.h"
#include "gpg/Bdf.h"

namespace scenemovie {
using namespace Moho;
struct Player final : IMauiMoviePlayer {
    Sample& data;
    explicit Player(Sample& value):data(value) { Sample::Created(); }
    ~Player() override { Sample::Released(); }
    bool Open(const char* name,bool arg1,int a,int b) override { return data.Open(name,arg1,a,b); }
    void Play(int pos) override { data.Play(pos); }
    void Pause(bool value) override { data.Pause(value); }
    void Restart() override { Sample::Restart(); }
    void Stop() override { Sample::Stop(); }
    bool IsLoaded() const override { return true; }
    bool IsFinished() const override { return data.Finished(); }
    void Update(bool value) override { data.Update(value); }
    int Width() const override { return data.Width(); }
    int Height() const override { return data.Height(); }
    int GetNumFrames() const override { return 0; }
    float GetFrameRate() const override { return 0; }
    const std::string& Subtitle() const override { return data.Title(); }
    std::shared_ptr<ID3DTextureSheet> Plane(unsigned i) override { Sample::Plane(i);return {}; }
};

} // namespace scenemovie