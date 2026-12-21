#pragma once
#include "SimConsole.h"
#include <stdexcept>

namespace Moho {
template<class T> T NeuralSetting(Sim& sim,const char* name) {
    SIM_RegisterVariables();
    auto* setting=dynamic_cast<TSimConVar<T>*>(CSimConCommand::Find(name));
    if (!setting) throw std::logic_error(name);
    return setting->Get(sim);
}
} // namespace Moho
