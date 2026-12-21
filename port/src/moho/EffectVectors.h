#pragma once
#include "ParticleTexture.h"
#include "gpg/fastvector.h"
#include "gpg/managed_fastvector.h"

namespace Moho {
using EffectParameters=gpg::fastvector_n<float,26>;                             // 0x73afe0
using EffectTextures=gpg::managed_fastvector_n<ParticleTexturePtr,3>;           // 0x73b000

void EFFECT_RegisterVectors();
} // namespace Moho
