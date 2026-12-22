#pragma once
#include "Console.h"
#include "gpg/Geometry.h"

namespace Moho {
class CameraList;
class SharedRandom;
struct SimConsoleContext;

class UserSpawnConsole {
public:
    static UserSpawnConsole& Get();
    UserSpawnConsole(Console&,SimConsoleContext&,const CameraList&,SharedRandom* random=nullptr);
    // Hosts may supply the WorldCamera pick and the UI feedback service.
    std::function<gpg::Vector3(float,float)> pick;
    std::function<void()> onUnknownUnit;                                       // 0x18f0c20 +0x20
private:
    bool HasSession() const;
    void CreateUnit(const ConsoleArgs&);
    void LotsOfProps(const ConsoleArgs&);
    void CreateProp(const ConsoleArgs&);
    SimConsoleContext& mView;
    const CameraList& mCameras;
    SharedRandom* mRandom;
    float mScreenX=0,mScreenY=0;                                                // 0x18cad54
    CConFunc mUnit,mProps,mProp;
};
} // namespace Moho
