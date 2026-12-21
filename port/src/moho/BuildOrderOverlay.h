#pragma once
#include "UserCommand.h"

namespace Moho {
class PrimitiveBatch;
class RUnitBlueprint;
class STIMap;
namespace draw {
struct Camera;
struct HeightField;
inline float footprintMinThickness=2;                                          // ui_FootprintMinThickness

struct BuildOrderTarget {
    virtual ~BuildOrderTarget()=default;
    virtual PrimitiveBatch& Queue()=0;
    virtual void Select(const char* technique)=0;
    virtual void White()=0;
};

void DrawBuildFootprint(PrimitiveBatch&,const Camera&,const RUnitBlueprint&,gpg::Vector3,
                        std::uint32_t color,const HeightField*,const STIMap&,
                        float minimumPixels=footprintMinThickness);            // 0xa5de70
unsigned DrawBuildOrders(BuildOrderTarget&,const Camera&,const UserCommandDB&,
                         const UserEntityMap&,const STIMap&,
                         float minimumPixels=footprintMinThickness);           // 0xa5e030
} // namespace draw
} // namespace Moho
