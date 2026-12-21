#pragma once
#include "gpg/RPointerType.h"

namespace Moho {
class NeuralNetworkLayer;
void NEURAL_RegisterArchive();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::NeuralNetworkLayer>
    =".PAVNeuralNetworkLayer@Moho@@";
} // namespace gpg