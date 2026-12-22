#pragma once
#include "MauiMovie.h"
#include "UIScene.h"

namespace Moho::ui {

// The scene owns the control and optional subtitle label. The playback
// object owns its player and must be released before the scene is reloaded.
class SceneMovie {
public:
    SceneMovie(Element& node,MauiMovieHost* host);                             // 0xb1def0
    bool Open(const char* path,bool fit,bool stream);                          // 0xb1e3e0
    void Play();                                                              // 0xb1e630
    void Stop();                                                              // 0xb1e660
    void Pause(bool value);                                                   // 0xb1e680, 0xb1e6a0
    void Suspend(bool value);                                                 // 0xb1e6c0
    void Update();                                                            // 0xb1e070
    void Draw(PrimitiveBatch&) const;                                          // 0xb1e160

    Element& node;
    Element* label=nullptr;
    bool loop=false,playing=false,suspended=false;
    int subtitle=-1,audio=-1;
    std::unique_ptr<IMauiMoviePlayer> player;
    std::string path;
private:
    MauiMovieHost* host;
};
} // namespace Moho::ui