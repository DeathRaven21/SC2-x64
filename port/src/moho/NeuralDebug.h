#pragma once
#include "DebugDraw.h"

namespace Moho {
class CAiBrain;
class NeuralNetwork;

namespace draw {
void AddScreenText(DebugDraw&,Point2 origin,const char*,int height,DebugDraw::Color); // 0x6668c0
}

void DrawNetworkErrors(const NeuralNetwork&,int column);                       // 0x668060
void DrawNetworkErrors(const CAiBrain&);                                      // 0x630460
} // namespace Moho