#pragma once
#include "NeuralNetworkArchive.h"
#include "gpg/RMapType.h"

namespace Moho {
class NeuralNetwork;
using NeuralNetworkRefs=std::map<std::string,NeuralNetwork*>;
void NEURAL_RegisterLinks();
} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::NeuralNetwork>
    =".PAVNeuralNetwork@Moho@@";
template<> void RMapType<std::string,Moho::NeuralNetwork*>::Load(ReadArchive*,void*,int,RRef*);
template<> void RMapType<std::string,Moho::NeuralNetwork*>::Save(WriteArchive*,void*,int,RRef*);
} // namespace gpg