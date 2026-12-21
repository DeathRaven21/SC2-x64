#pragma once
#include "CameraUpdate.h"
#include "Camera.h"
#include "Console.h"
#include <memory>
#include <vector>

namespace Moho {
struct SimConsoleContext;
struct SimFrame;

// A local player owns the camera objects. Removing a camera releases
// its cached visibility before the scene or the camera goes away.
class CameraList {
public:
    static CameraList& Get();
    CameraUpdate& Add(CameraImpl&);
    void Remove(CameraImpl&);                                                  // 0x9c1150
    CameraImpl* Find(const char* name) const;                                 // 0x9c11a0
    std::vector<CameraImpl*> Cameras() const;                                 // 0x9c1480
    std::vector<draw::Camera> Views() const;                                  // 0x9c13c0
    void ResetWorld(const STIMap&);                                            // 0x9c1230
    void Advance(const STIMap&,float fraction,float seconds,const CameraScene* scene=nullptr,
                 bool cinematic=false,SharedRandom* random=nullptr);           // 0x9c1260
    void Apply(const UserEntityMap&,const SimFrame&);
private:
    struct Entry {
        CameraImpl* camera;
        std::unique_ptr<CameraUpdate> update;
    };
    std::vector<Entry> entries;
};

class CameraTrackingConsole {
public:
    CameraTrackingConsole(Console&,SimConsoleContext&,const CameraList&);
private:
    CConFunc mTrack;
};
} // namespace Moho
