#pragma once
#include "MovieCodec.h"

namespace Moho {
// Software video service for the PC USM files. The UI and timing code
// continue to own CMovie, its worker, and the three D3D texture planes.
std::unique_ptr<MovieCodecHost> CreateUsmVideoHost();
} // namespace Moho
