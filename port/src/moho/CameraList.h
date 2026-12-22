#pragma once
#include "CameraUpdate.h"
#include "CameraDefaults.h"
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
    CameraList()=default;
    CameraList(const CameraList&)=delete;
    CameraList& operator=(const CameraList&)=delete;
    ~CameraList();
    CameraDefaults& Defaults() { return defaults; }
    // Create owns its camera. Add borrows an existing view.
    CameraImpl& Create(const char* name,const STIMap&,lua_State* =nullptr,
                       GameTimeSource::Sample={});                            // 0x9c1090
    void Shutdown(std::vector<std::unique_ptr<CameraImpl>>* skipped=nullptr);   // 0x9c0ff0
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
        std::unique_ptr<CameraImpl> owner;
        std::unique_ptr<CameraUpdate> update;
    };
    friend class CameraImpl;
    std::unique_ptr<CameraImpl> Detach(CameraImpl&);                            // 0x9c1300
    std::vector<Entry> entries;
    CameraDefaults defaults;
};

class CameraTrackingConsole {
public:
    CameraTrackingConsole(Console&,SimConsoleContext&,const CameraList&);
private:
    CConFunc mTrack;
};
} // namespace Moho
