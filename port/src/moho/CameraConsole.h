#pragma once
#include "Camera.h"
#include "CameraLua.h"
#include "ConsoleVariables.h"
#include <memory>
#include <vector>

namespace Moho {
class CameraList;
namespace draw {
class CameraCommands {
public:
    explicit CameraCommands(Console&);
    CameraCommands(Console&,CameraList&);
private:
    std::vector<std::unique_ptr<CConCommand>> commands;
};
} // namespace draw
} // namespace Moho