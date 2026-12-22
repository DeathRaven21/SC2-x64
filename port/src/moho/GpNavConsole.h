#pragma once
#include "ConsoleVariables.h"

namespace Moho {
class CameraList;
class NavigationDebugCommands;
class NavigationManager;
class Sim;
class Unit;
struct SimConsoleContext;
namespace draw { struct Camera; }

class GpNavConsole {
public:
    static GpNavConsole& Get();
    GpNavConsole(Console&,SimConsoleContext&,NavigationDebugCommands&,const CameraList&);

    // The local host keeps the binding inside the simulation lifetime.
    // A detached player may still issue the ordinary dbg overlay command.
    class Session {
        friend class GpNavConsole;
    public:
        Session(GpNavConsole&,Sim&);
        ~Session();
        Session(const Session&)=delete;
        Session& operator=(const Session&)=delete;
        bool cursorValid=false;                                                // view +0x50c
        float fraction=1;                                                       // view +0x47c
        const draw::Camera* camera=nullptr;
        float distance=0;
    private:
        GpNavConsole& owner;
        Sim& sim;
        NavigationManager* manager;
    };

private:
    void Toggle();                                                              // 0xa326a0
    void SetDebugUnit(Unit*);
    Unit* Pick(const draw::Camera&,float distance) const;
    Unit* Selected() const;
    Console& mConsole;
    SimConsoleContext& mView;
    NavigationDebugCommands& mNavigation;
    const CameraList& mCameras;
    Session* mSession=nullptr;
    CConFunc mOverlay;
    TConVar<float> mTolerance;
};
} // namespace Moho
